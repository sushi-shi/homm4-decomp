"""homm4.core.coff - the one reader and writer of i386 COFF objects and archives."""
from __future__ import annotations

import struct
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path

CODE, INITIALIZED, UNINITIALIZED, COMDAT = 0x20, 0x40, 0x80, 0x1000
DIR32, DIR32NB, SECTION, SECREL, REL32 = 6, 7, 10, 11, 20
EXTERNAL, STATIC, LABEL, FUNCTION, FILE, SECTION_CLASS, WEAK = 2, 3, 6, 101, 103, 104, 105
FUNCTION_TYPE = 0x20
ALIAS = 3                   # of a weak symbol: LINK takes the other name and looks no further
COMPILER = "@comp.id"       # the symbol in which a compiler signs: product << 16 | build


@dataclass(slots=True)
class Relocation:
    offset: int
    symbol: Symbol
    kind: int


@dataclass(slots=True, eq=False)
class Symbol:
    name: str
    value: int
    section: int            # 1-based; 0 undefined, -1 absolute, -2 debug
    type: int
    storage: int
    aux: bytes = b""

    @property
    def common(self) -> bool:
        return self.section == 0 and self.storage == EXTERNAL and self.value > 0


@dataclass(slots=True, eq=False)
class Section:
    name: str
    flags: int
    data: bytes             # empty for uninitialized data, whose length is `size`
    size: int
    relocations: list[Relocation] = field(default_factory=list)
    lines: list[tuple[int, int]] = field(default_factory=list)      # (symbol index or offset, line)

    @property
    def code(self) -> bool:
        return bool(self.flags & CODE)

    @property
    def once(self) -> bool:
        """A COMDAT section: LINK takes the first of its name, and only if something refers to it."""
        return bool(self.flags & COMDAT)

    @property
    def align(self) -> int:
        return 1 << max(0, (self.flags >> 20 & 15) - 1)


class Coff:
    def __init__(self, sections: list[Section] = (), symbols: list[Symbol] = (), stamp: int = 0):
        self.sections, self.symbols, self.stamp = list(sections), list(symbols), stamp

    @classmethod
    def read(cls, path: Path) -> Coff:
        return cls.parse(Path(path).read_bytes(), str(path))

    @classmethod
    def parse(cls, data: bytes, where: str, *, neutral: bool = False) -> Coff:
        machine, count, stamp, table, total, optional, _ = struct.unpack_from("<HHIIIHH", data)
        if machine != 0x14C and not (neutral and machine == 0):
            raise ValueError(f"{where}: not an i386 COFF object (machine {machine:#x})")
        strings = table + 18 * total

        def text(raw: bytes) -> str:
            if raw[:4] == b"\0\0\0\0":
                start = strings + struct.unpack_from("<I", raw, 4)[0]
                raw = data[start:data.index(b"\0", start)]
            return raw.rstrip(b"\0").decode("latin-1")

        symbols: dict[int, Symbol] = {}
        at = 0
        while at < total:
            raw = data[table + 18 * at:table + 18 * at + 18]
            value, section, kind, storage, aux = struct.unpack_from("<IhHBB", raw, 8)
            extra = data[table + 18 * (at + 1):table + 18 * (at + 1 + aux)]
            symbols[at] = Symbol(text(raw[:8]), value, section, kind, storage, extra)
            at += 1 + aux
        sections = []
        for at in range(20 + optional, 20 + optional + 40 * count, 40):
            size, raw, relocations, lines, fixups, numbers, flags = struct.unpack_from("<IIIIHHI", data, at + 16)
            name = data[at:at + 8]
            if name[:1] == b"/":
                name = b"\0\0\0\0" + struct.pack("<I", int(name[1:].rstrip(b"\0")))
            section = Section(text(name), flags, data[raw:raw + size] if raw else b"", size)
            for i in range(fixups):
                offset, index, kind = struct.unpack_from("<IIH", data, relocations + 10 * i)
                section.relocations.append(Relocation(offset, symbols[index], kind))
            section.lines = [struct.unpack_from("<IH", data, lines + 6 * i) for i in range(numbers if lines else 0)]
            sections.append(section)
        result = cls(sections, list(symbols.values()), stamp)
        result.by_index = symbols
        return result

    def write(self) -> bytes:
        """The object, with zero as its time stamp and without line numbers."""
        strings = bytearray(4)

        def name(text: str) -> bytes:
            raw = text.encode("latin-1")
            if len(raw) <= 8:
                return raw.ljust(8, b"\0")
            start = len(strings)
            strings.extend(raw + b"\0")
            return struct.pack("<II", 0, start)

        index, total = {}, 0
        for symbol in self.symbols:
            index[symbol] = total
            total += 1 + len(symbol.aux) // 18
        headers, body, at = bytearray(), bytearray(), 20 + 40 * len(self.sections)
        for section in self.sections:
            raw = at + len(body) if section.data else 0
            body += section.data
            fixups = at + len(body) if section.relocations else 0
            for fixup in section.relocations:
                body += struct.pack("<IIH", fixup.offset, index[fixup.symbol], fixup.kind)
            label = section.name.encode("latin-1")
            if len(label) > 8:
                label = b"/%d" % struct.unpack("<II", name(section.name))[1]
            headers += label.ljust(8, b"\0") + struct.pack(
                "<IIIIIIHHI", 0, 0, section.size, raw, fixups, 0, len(section.relocations), 0, section.flags)
        table = b"".join(
            name(s.name) + struct.pack("<IhHBB", s.value, s.section, s.type, s.storage, len(s.aux) // 18) + s.aux
            for s in self.symbols)
        struct.pack_into("<I", strings, 0, len(strings))
        header = struct.pack("<HHIIIHH", 0x14C, len(self.sections), 0, at + len(body), total, 0, 0)
        return bytes(header + headers + body + table + strings)

    def defined(self, section: int) -> list[Symbol]:
        """The symbols of a section (1-based) by offset, without the section's own."""
        return sorted((s for s in self.symbols if s.section == section and s.storage in (EXTERNAL, STATIC, LABEL)
                       and s.name != self.sections[section - 1].name), key=lambda s: s.value)


def members(path: Path) -> Iterator[tuple[str, bytes]]:
    """(name, bytes) of every object of an archive; import members are left out."""
    data = Path(path).read_bytes()
    if data[:8] != b"!<arch>\n":
        raise ValueError(f"{path}: not an archive")
    at, names = 8, b""
    while at + 60 <= len(data):
        name, size = data[at:at + 16].rstrip(), int(data[at + 48:at + 58])
        body = data[at + 60:at + 60 + size]
        at += 60 + size + size % 2
        if name == b"//":
            names = body
        elif name != b"/":
            if name.startswith(b"/"):
                start = int(name[1:])
                name = names[start:names.index(b"\0", start)]
            if body[:2] == b"\x4c\x01":
                yield name.decode("latin-1").rstrip("/").replace("\\", "/").rsplit("/", 1)[-1], body


def public_names(path: Path) -> list[str]:
    """The names an archive supplies, from its first directory."""
    data = Path(path).read_bytes()
    body = data[68:68 + int(data[56:66])]
    return [name.decode("latin-1") for name in body[4 + 4 * struct.unpack_from(">I", body)[0]:].split(b"\0") if name]


def published(name: str, body: bytes) -> list[str]:
    """The public names of a member."""
    return [symbol.name for symbol in Coff.parse(body, name).symbols if symbol.storage == EXTERNAL and symbol.section != 0]


def archive(path: Path, files: list[tuple[str, bytes]]) -> None:
    """Write a library: the two directories of public names (LINK reads the second, sorted one), then the objects."""
    public = [(symbol, at) for at, (name, body) in enumerate(files) for symbol in published(name, body)]
    ordered = sorted(public, key=lambda item: item[0].encode("latin-1"))
    texts = [b"".join(name.encode("latin-1") + b"\0" for name, _ in names) for names in (public, ordered)]

    def member(name: str, body: bytes) -> bytes:
        header = name.ljust(16) + "0".ljust(12) + " " * 12 + "0".ljust(8) + str(len(body)).ljust(10) + "`\n"
        return header.encode("latin-1") + body + b"\n" * (len(body) % 2)

    bodies = [member(f"{name}/", body) for name, body in files]
    sizes = [4 + 4 * len(public) + len(texts[0]), 8 + 4 * len(files) + 2 * len(public) + len(texts[1])]
    at, starts = 8 + sum(60 + size + size % 2 for size in sizes), []
    for body in bodies:
        starts.append(at)
        at += len(body)
    first = struct.pack(f">I{len(public)}I", len(public), *(starts[at] for _, at in public)) + texts[0]
    second = (struct.pack(f"<I{len(files)}I", len(files), *starts)
              + struct.pack(f"<I{len(public)}H", len(public), *(at + 1 for _, at in ordered)) + texts[1])
    path.write_bytes(b"!<arch>\n" + member("/", first) + member("/", second) + b"".join(bodies))


def signature(compiler: tuple[int, int] | None) -> list[Symbol]:
    """The symbol of a compiler (product, build). Visual C++ 5.0 and older ones write none."""
    return [Symbol(COMPILER, compiler[0] << 16 | compiler[1], -1, 0, STATIC)] if compiler else []


def sign(object_: Coff, compiler: tuple[int, int] | None) -> bool:
    """Give the object the number of another compiler, which LINK counts in the Rich header of the program; whether it had another one."""
    ours, theirs = [symbol for symbol in object_.symbols if symbol.name == COMPILER], signature(compiler)
    if [symbol.value for symbol in ours] == [symbol.value for symbol in theirs]:
        return False
    object_.symbols = [*theirs, *(symbol for symbol in object_.symbols if symbol not in ours)]
    return True
