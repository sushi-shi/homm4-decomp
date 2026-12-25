"""homm4.mac.pef - the container of a Classic Mac program: its sections, and where each pointer in its data leads.

    Heroes 4.pef --> code (section 0), data (section 1, packed), loader --> pointers: offset in the data -> code, data or an import

The format is that of Apple's PEFBinaryFormat.h and of "Mac OS Runtime Architectures", chapter 8. Taken over from homm3.mac.pef and
homm3.mac.loader. A program has no addresses of its own, so every place here is an offset in its section.
"""
from __future__ import annotations

import struct
from pathlib import Path
from typing import NamedTuple

CODE, DATA = 0, 1


class Place(NamedTuple):
    section: int
    offset: int


class Import(NamedTuple):
    library: str
    name: str


def unpacked(packed: bytes, size: int) -> bytes:
    """The five operations of a packed data section."""
    result, at = bytearray(), 0

    def take(count: int) -> bytes:
        nonlocal at
        at += count
        if at > len(packed):
            raise ValueError("packed data ends too early")
        return packed[at - count:at]

    def number() -> int:
        value = 0
        while True:
            byte = take(1)[0]
            value = value << 7 | byte & 0x7F
            if not byte & 0x80:
                return value

    while at < len(packed):
        first = take(1)[0]
        kind, count = first >> 5, first & 31 or number()
        if kind == 0:
            result += bytes(count)
        elif kind == 1:
            result += take(count)
        elif kind == 2:
            times = number() + 1
            result += take(count) * times
        elif kind in (3, 4):
            other, times = number(), number()
            common = take(count) if kind == 3 else bytes(count)
            for _ in range(times):
                result += common + take(other)
            result += common
        else:
            raise ValueError(f"packed data with operation {kind}")
    if len(result) != size:
        raise ValueError(f"packed data gives {len(result)} bytes, not {size}")
    return bytes(result)


class Pef:
    def __init__(self, path: Path):
        data = path.read_bytes()
        if data[:12] != b"Joy!peffpwpc":
            raise ValueError(f"{path}: no PowerPC program")
        self.sections, self.sizes, loader = [], [], None
        for index in range(struct.unpack_from(">H", data, 32)[0]):
            start = 40 + 28 * index
            _, _, total, size, packed, offset, kind = struct.unpack_from(">iIIIIIB", data, start)
            body = data[offset:offset + packed]
            if kind == 4:
                loader = body
                continue
            body = unpacked(body, size) if kind == 2 else body
            self.sections.append(body + bytes(max(0, total - len(body))))
            self.sizes.append(size)
        self.pointers: dict[int, Place | Import] = {}
        self._load(loader)

    @property
    def code(self) -> bytes:
        return self.sections[CODE]

    @property
    def data(self) -> bytes:
        return self.sections[DATA]

    def _load(self, loader: bytes) -> None:
        entry, at, _, _, _, _, libraries, imports, headers, relocations, strings, *_ = struct.unpack_from(">iIiIiI8I", loader)

        def name(offset: int) -> str:
            start = strings + offset
            return loader[start:loader.index(b"\0", start)].decode("mac_roman")

        self.imports, owner = [], [""] * imports
        for index in range(libraries):
            label, _, _, count, first = struct.unpack_from(">5I", loader, 56 + 24 * index)
            owner[first:first + count] = [name(label)] * count
        for index in range(imports):
            word, = struct.unpack_from(">I", loader, 56 + 24 * libraries + 4 * index)
            self.imports.append(Import(owner[index], name(word & 0xFFFFFF)))
        for index in range(headers):
            section, _, count, offset = struct.unpack_from(">HHII", loader, 56 + 24 * libraries + 4 * imports + 12 * index)
            if section != DATA:
                raise ValueError(f"relocations in section {section}")
            self._relocate(struct.unpack_from(f">{count}H", loader, relocations + offset))
        #: What r2 holds in every function of the program.
        self.toc = self.pointers[at + 4].offset if entry == DATA else None

    def _relocate(self, words: tuple[int, ...]) -> None:
        at, next_import, code, data = 0, 0, CODE, DATA

        def fix(section: int | None = None, symbol: int | None = None) -> None:
            nonlocal at
            value, = struct.unpack_from(">I", self.data, at)
            self.pointers[at] = self.imports[symbol] if symbol is not None else Place(section, value)
            at += 4

        def run(start: int, end: int) -> None:
            nonlocal at, next_import, code, data
            here = start
            while here < end:
                word, second = words[here], words[here + 1] if here + 1 < len(words) else 0
                kind, low, long = word >> 9, word & 0x1FF, word >> 9 in range(0x50, 0x60)
                if kind < 0x20:
                    at += (word >> 6 & 0xFF) * 4
                    for _ in range(word & 63):
                        fix(data)
                elif kind <= 0x25:
                    for _ in range(low + 1):
                        if kind in (0x20, 0x22, 0x23):
                            fix(code)
                        if kind in (0x21, 0x22, 0x23, 0x24):
                            fix(data)
                        if kind in (0x22, 0x24):
                            at += 4
                        if kind == 0x25:
                            fix(symbol=next_import)
                            next_import += 1
                elif kind in (0x30, 0x52, 0x53):
                    index = low if kind == 0x30 else (word & 0x3FF) << 16 | second
                    fix(symbol=index)
                    next_import = index + 1
                elif kind == 0x31:
                    code = low
                elif kind == 0x32:
                    data = low
                elif kind == 0x33:
                    fix(low)
                elif kind in range(0x40, 0x48):
                    at += (word & 0xFFF) + 1
                elif kind in (0x50, 0x51):
                    at = (word & 0x3FF) << 16 | second
                elif kind in range(0x48, 0x50) or kind in (0x58, 0x59):
                    count = (word >> (6 if long else 8) & 15) + 1
                    for _ in range((word & 63) << 16 | second if long else (word & 255) + 1):
                        run(here - count, here)
                else:
                    raise ValueError(f"relocation {kind:#x}")
                here += 2 if long else 1

        run(0, len(words))
