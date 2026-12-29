"""Use the two Stingray libraries from the user's copy of the campaign editor.

The game does not use either. The editor uses MFC from the SDK and the
Objective Toolkit and Foundation from its own pinned program. Only the ranges
in toolkit-sections.tsv are link inputs. Keep these out of the sources, the
function comparisons and the repository.

Each range becomes a relocatable section. Local transfers within a section
already have the right displacement. Crossings need symbols, as do the
addresses of code, data and imports. Resolve references out of the libraries
against the editor's objects, the SDK and the import libraries. The caller
writes one object in the build folder, not a purported original .lib.
"""
from __future__ import annotations

import hashlib
import struct
from collections import defaultdict
from collections.abc import Iterator
from dataclasses import dataclass
from pathlib import Path

import capstone

from homm4 import model
from homm4.census import libraries, library_objects, rtti
from homm4.compile import cc
from homm4.core import coff, image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.project import ROOT, find_ci, sources, toolchain
from homm4.delink import targets


@dataclass(frozen=True)
class Part:
    library: str
    name: str
    start: int
    end: int
    alignment: int

    def __contains__(self, address: int) -> bool:
        return self.start <= address < self.end

    def section(self, program: Pe) -> coff.Section:
        size = self.end - self.start
        if self.name.startswith(".text"):
            flags = 0x60000020
        elif self.name == ".bss":
            flags = 0xC0000080
        elif self.name in (".data", ".CRT$XCU"):
            flags = 0xC0000040
        else:
            flags = 0x40000040
        data = b"" if self.name == ".bss" else program.read(self.start, size)
        return coff.Section(self.name, flags | (self.alignment.bit_length() << 20), data, size)


def parts() -> list[Part]:
    spans = []
    for row in tsv.read(tables.RETAIL / "toolkit-sections.tsv"):
        span = Part(row["library"], row["section"], int(row["start"], 16), int(row["end"], 16), int(row["alignment"]))
        if (span.start >= span.end or span.library not in ("toolkit", "foundation") or span.alignment not in (1, 4, 16)
                or span.start % span.alignment or any(p.start < span.end and span.start < p.end for p in spans)):
            raise SystemExit(f"[link] invalid or overlapping Stingray contribution at {span.start:#x}")
        spans.append(span)
    return spans


def original() -> Pe:
    pin = image.pin()
    path = ROOT / pin["path"]
    if image.KEY != "editor" or not path.is_file():
        raise SystemExit("[link] supply the original campaign editor with homm4 --image editor init --exe PATH")
    if path.stat().st_size != pin["size"] or hashlib.sha256(path.read_bytes()).hexdigest() != pin["sha256"]:
        raise SystemExit(f"[link] {path} is not the pinned campaign editor")
    return Pe(path)


def transfers(program: Pe, code: list[tuple[int, int]]) -> Iterator[tuple[int, int, int]]:
    """REL32 calls and branches. The end of the instructions precedes any switch table."""
    dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for start, size in code:
        for at, length, mnemonic, operand in dis.disasm_lite(program.read(start, size), start):
            if (length == 5 and mnemonic in ("call", "jmp") or length == 6 and mnemonic.startswith("j")) and operand.startswith("0x"):
                yield at + length - 4, int(operand, 16), coff.REL32


def fields(program: Pe, spans: list[Part]) -> Iterator[tuple[int, int, int]]:
    """Site, destination and COFF relocation kind for each field of the two libraries."""
    def owns(rva: int) -> bool:
        return any(rva in part for part in spans)

    low, high = program.text.rva, program.section(".data").end
    code = [(f.rva, f.code) for f in tables.functions() if owns(f.rva)]
    handlers = [(int(row["rva"], 16), int(row["size"], 16)) for row in tsv.read(targets.FUNCLETS) if owns(int(row["owner"], 16))]
    absolute = {site for site in tables.relocs() if owns(site)}
    # The census leaves the exception funclets to a separate pass. They have no switch tables.
    dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for at, size in handlers:
        if not owns(at) or not owns(at + size - 1):
            raise SystemExit(f"[link] exception handler outside the Stingray ranges at {at:#x}")
        for ins in dis.disasm(program.read(at, size), at):
            if ins.size >= 5 and ins.bytes[0] not in (0xE8, 0xE9):
                site = ins.address + ins.size - 4
                if low <= program.dword(site) - program.base < high:
                    absolute.add(site)
    for site in sorted(absolute):
        yield site, program.dword(site) - program.base, coff.DIR32
    yield from transfers(program, code + handlers)

    for part in spans:
        if part.name.startswith(".text") or part.name == ".bss":
            continue
        for site in range(part.start, part.end - 3, 4):
            value = program.dword(site)
            if not low <= value - program.base < high:
                continue
            # A colour in the standard colour table, and the final word of a padded string.
            # Even "SECWorkbook" and "SECControlBarInfoEx" end in plausible local addresses.
            if site == 0x35C3F8 and value == 0x808080:
                continue
            if part.name in (".rdata", ".data") and site > part.start and all(32 <= c < 127 for c in program.read(site - 4, 7)):
                continue
            yield site, value - program.base, coff.DIR32


def imports(program: Pe) -> dict[int, str]:
    """The SDK supplies the stdcall suffix. An ordinal import needs its name from names.tsv."""
    entries = program.imports()
    symbols = {}
    folder = toolchain("msvc6-sp5") / "lib"
    for dll in {dll for dll, _ in entries.values()}:
        path = dll.partition(".")[0] + ".lib"
        if not (folder / path.upper()).is_file():
            continue
        for name in coff.public_names(find_ci(folder, path)):
            if name.startswith("__imp__"):
                symbols[dll, name[7:].partition("@")[0]] = name
    return {rva: symbols[key] for rva, key in entries.items() if key in symbols}


def callers() -> tuple[set[str], set[str]]:
    """Public symbols of the compiled editor and the names it still needs."""
    defined, used = set(), set()
    for unit in sources():
        obj = coff.Coff.read(cc.BASE / (unit + ".obj"))
        for symbol in obj.symbols:
            if symbol.storage == coff.EXTERNAL:
                if symbol.section > 0 or symbol.common:
                    defined.add(symbol.name)
                elif symbol.section == 0:
                    used.add(symbol.name)
    return defined, used - defined


def sdk(program: Pe, spans: list[Part]) -> tuple[set[str], dict[bytes, str], dict[int, set[str]]]:
    """The editor only names the SDK routines it uses itself. Recover the other names
    and constants from the matching library sections and their own relocations.
    """
    sdk_names, constants, locations = set(), {}, defaultdict(set)
    zones = [(a, b) for lib, a, b in library_objects.zones(program.text.end) if lib == "nafxcw"]
    placed = [p for p in libraries.placed(program, zones[0][0], zones[-1][1]) if not any(p.at in part for part in spans)]
    for p in placed:
        for offset, _, name in p.section.parts:
            locations[p.at + offset].add(name)
    for name, addresses in library_objects.targets(program, placed).items():
        for at in addresses:
            locations[at].add(name)
    for compiler, relative in libraries.archives():
        for member, data in coff.members(toolchain(compiler) / relative):
            obj = coff.Coff.parse(data, member)
            for s in obj.symbols:
                if s.storage != coff.EXTERNAL or (s.section <= 0 and not s.common):
                    continue
                sdk_names.add(s.name)
                if s.section > 0 and s.value == 0 and s.name.startswith("??_C@"):
                    section = obj.sections[s.section - 1]
                    if not section.relocations:
                        constants[section.data] = s.name
    return sdk_names, constants, locations


def descriptor(program: Pe, types: rtti.Types, at: int) -> str:
    """A virtual table or type record identifies its class even where the SDK's code matches several."""
    if at in types.tables:
        return "??_7" + types.tables[at].class_ + "6B@"
    if at in types.names or program.read(at + 8, 4) == b".PAV":
        return "??_R0" + program.cstring(at + 8)[1:].decode("latin-1") + "@8"
    head = program.dword(at) - program.base
    if head in types.names:
        return "??_R1A@?0A@A@" + types.names[head] + "8"
    if program.dword(at + 8) == 0xFFFF and program.section_at(head):
        name = program.cstring(head).decode("latin-1")
        return f"?class{name}@{name}@@2UCRuntimeClass@@B"
    return ""


def bindings(program: Pe, spans: list[Part], destinations: set[int], given: set[str],
             wanted: set[str]) -> tuple[dict[int, set[str]], dict[int, tuple[str, int]]]:
    """Symbols to define and the (name, addend) of each external target."""
    names, constants, found = sdk(program, spans)
    public = names | given
    dlls = imports(program)
    types = rtti.Types(program)
    define, local = defaultdict(set), defaultdict(list)
    toolkit_slots = {int(row["rva"], 16) for row in tsv.read(library_objects.VIRTUALS) if row["code"].startswith("SEC")}
    for row in tsv.read(model.OUTPUT):
        at, name = int(row["rva"], 16), row["name"]
        if row["scope"] != "-":
            continue
        if name in wanted and (any(at in p for p in spans) or at in toolkit_slots and "@SEC" in name):
            define[at].add(name)
        if name in public or name.startswith("__imp__"):
            # Prefer the MFC base member for a body LINK folded with an editor method.
            local[at].append((row["origin"] == "runtime", name not in names, "@CObject@@" not in name,
                              row["kind"] == "fold", len(name), name))

    external = {}
    for at in sorted(destinations | define.keys()):
        if any(at in p for p in spans):
            continue
        if at in dlls:
            external[at] = dlls[at], 0
            continue
        if not program.in_text(at):
            name = descriptor(program, types, at)
            if name in public:
                external[at] = name, 0
                continue
        # The toolbar reads a member of MFC's AUX_DATA, not the start
        # of a separate object. The SDK's own references locate the base.
        if "?afxData@@3UAUX_DATA@@A" in found.get(at - 0x50, ()):
            external[at] = "?afxData@@3UAUX_DATA@@A", 0x50
            continue
        if at in local:
            external[at] = min(local[at])[-1], 0
        elif matches := found[at] & public:
            external[at] = min(matches, key=lambda n: (len(n), n)), 0
        elif not program.in_text(at) and (name := constants.get(program.cstring(at) + b"\0")):
            external[at] = name, 0
        else:
            raise SystemExit(f"[link] no public name for a Stingray reference to {at:#x}")
    return define, external


def make(program: Pe) -> coff.Coff:
    spans = parts()
    sections = [part.section(program) for part in spans]
    obj = coff.Coff(sections)
    bodies = {f.rva for f in tables.functions()}
    fixups = sorted(fields(program, spans))
    define, external = bindings(program, spans, {dest for _, dest, _ in fixups}, *callers())
    symbols = {}
    aliases = []

    def address(rva: int) -> tuple[int, int]:
        for index, part in enumerate(spans, 1):
            if rva in part:
                return index, rva - part.start
        return 0, 0

    def symbol(rva: int) -> coff.Symbol:
        if rva not in symbols:
            index, offset = address(rva)
            names = sorted(define.get(rva, ()))
            storage = coff.EXTERNAL if not index or names else coff.STATIC
            kind = coff.FUNCTION_TYPE if rva in bodies else 0
            if index:
                name = names[0] if names else f"stingray_{rva:x}"
                for other in names[1:]:
                    obj.symbols.append(coff.Symbol(other, offset, index, kind, coff.EXTERNAL))
            else:
                name, _ = external[rva]
                aliases.extend((other, len(obj.symbols)) for other in names)
            symbols[rva] = coff.Symbol(name, offset, index, kind, storage)
            obj.symbols.append(symbols[rva])
        return symbols[rva]

    for rva in sorted(define):
        symbol(rva)
    data = [bytearray(s.data) for s in sections]
    last = -4
    for site, dest, kind in fixups:
        index, offset = address(site)
        if site < last + 4 or not index or offset + 4 > len(data[index - 1]):
            raise SystemExit(f"[link] overlapping or out-of-range Stingray relocation at {site:#x}")
        last = site
        if kind == coff.REL32 and dest in spans[index - 1]:
            continue
        target = symbol(dest)
        addend = external[dest][1] if not target.section else 0
        struct.pack_into("<I", data[index - 1], offset, addend)
        obj.sections[index - 1].relocations.append(coff.Relocation(offset, target, kind))
    for section, block in zip(sections, data):
        section.data = bytes(block)

    # LINK folded a few one-instruction overrides with identical functions outside
    # these ranges. Refer to the surviving definition. Append all weak aliases
    # last because each of their auxiliary records takes a COFF symbol index.
    for name, index in aliases:
        obj.symbols.append(coff.Symbol(name, 0, 0, 0, coff.WEAK, struct.pack("<II10x", index, coff.ALIAS)))
    return obj


def write(folder: Path) -> str:
    file = folder / "stingray.obj"
    obj = make(original())
    tsv.write_if_changed(file, obj.write())
    count = sum(len(s.relocations) for s in obj.sections)
    print(f"[link] Objective Toolkit and Foundation from the original editor, {len(obj.sections)} sections, {count:,} relocations")
    return file.name
