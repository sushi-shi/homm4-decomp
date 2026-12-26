"""homm4.build.rebuilt - SmartHeap's objects for LINK, from our source in vendor/smartheap-6.01.

    objdiff/base/heap.obj    | .data | .bss | .text MemPoolShrink | .text ...                   | .text _shi_newPage | ...
    in haw32m.lib            | .data | .bss | .text MemPoolShrink | .text dropped: cc cc cc ... | .text _shi_newPage | ...

Two things are done to what the compiler wrote:

    dropped functions    PLACEHOLDERS stand where the maker's object had them, since each function that LINK meets has a part in its
                         choices. homm4.build.stand_ins tells more; config/retail/smartheap.tsv has the names, lengths and places
    functions not exact  the original's bytes stand in for ours, with the function's exception table: CUT OUT, NOT RECONSTRUCTED.
                         Each of the others comes from the source

A function is exact if its section has the original's bytes but for the relocated fields. Whether these lead to the right place, and
whether the data is right, shows `homm4 link-diff`.
"""
from __future__ import annotations

import struct
from bisect import bisect_right
from functools import cache
from typing import NamedTuple

from homm4 import model
from homm4.build import stand_ins
from homm4.build.stand_ins import Placeholder, Range
from homm4.compile import cc
from homm4.core import coff, placeholders, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW

#: What a COMDAT section says of itself (homm4.core.placeholders.about): where the number of the section stands that it belongs to, and
#: how LINK chooses.
PARENT, SELECTION, BELONGS = 12, 14, 5


class Rebuilt(NamedTuple):
    file: str
    data: bytes
    cut: list[Range]                        # what of it is the original's


class Names:
    """The symbols of one object by the addresses that the original's code refers to."""

    def __init__(self, unit: str, object_: coff.Coff, image: Pe):
        self.unit, self.object, self.slots = unit, object_, image.imports()
        self.known = {int(row["rva"], 16): row["name"] for row in tsv.read(model.OUTPUT)
                      if row["scope"] in ("-", unit) and row["kind"] != "fold"}
        self.data = sorted(rva for rva in self.known if any(rva in part for part in stand_ins.ranges()["haw32m"] if part.section != ".text"))

    def called(self, rva: int) -> str:
        if rva in self.slots:
            return stand_ins.system_imports()[self.slots[rva][1]]
        if rva in self.known:
            return self.known[rva]
        raise SystemExit(f"[link] {self.unit} refers to {rva:#x}, which has no name")

    def target(self, rva: int, new: list[coff.Symbol]) -> tuple[coff.Symbol, int]:
        """The symbol, and how far behind it the address is. One that the object lacks is added to `new`."""
        behind = 0
        if rva not in self.slots and rva not in self.known and (at := bisect_right(self.data, rva)):
            behind = rva - self.data[at - 1]
        return self.symbol(self.called(rva - behind), new), behind

    def symbol(self, name: str, new: list[coff.Symbol]) -> coff.Symbol:
        for symbol in (*self.object.symbols, *new):
            if symbol.name == name:
                return symbol
        new.append(coff.Symbol(name, 0, 0, 0, coff.EXTERNAL))
        return new[-1]


def section_of(object_: coff.Coff, name: str) -> int:
    return next((symbol.section for symbol in object_.symbols if symbol.name == name and symbol.section > 0), 0)


def anchor_of(object_: coff.Coff, number: int) -> coff.Symbol:
    """The symbol of a section: the first one, with its name."""
    return next(symbol for symbol in object_.symbols if symbol.section == number)


def parent(anchor: coff.Symbol) -> int:
    """The number of the section that this one belongs to, or 0."""
    return struct.unpack_from("<H", anchor.aux, PARENT)[0] if anchor.aux[SELECTION] == BELONGS else 0


def is_exact(section: coff.Section, image: Pe, part: Range) -> bool:
    if section.size != part.end - part.start:
        return False
    ours, theirs = bytearray(section.data), bytearray(image.read(part.start, section.size))
    for fixup in section.relocations:
        ours[fixup.offset:fixup.offset + 4] = theirs[fixup.offset:fixup.offset + 4] = bytes(4)
    return ours == theirs


def cut(names: Names, image: Pe, part: Range) -> list[Range]:
    """Put the original's bytes into the place of a function, and of its exception table: the ranges."""
    object_, number = names.object, section_of(names.object, part.function)
    function = next(symbol for symbol in object_.symbols if symbol.name == part.function)
    new: list[coff.Symbol] = []
    owned = [at for at, section in enumerate(object_.sections, 1)
             if section.name == ".rdata" and section.once and parent(anchor_of(object_, at)) == number]
    # Only its own code refers to the table, so the address has no name.
    sites = stand_ins.references(image, [part])[part]
    tables_ = sorted({to for _, _, to in sites if to not in names.known and image.section_at(to).name == ".rdata" and to not in names.slots})
    if len(tables_) != len(owned):
        raise SystemExit(f"[link] {part.function}: {len(owned)} exception tables, the original has {len(tables_)}")
    ranges = [part]
    leads = {to: (anchor_of(object_, at), 0) for to, at in zip(tables_, owned)}
    leads |= {to: names.target(to, new) for _, _, to in sites if to not in leads}

    def fill(at: int, start: int, size: int, fields: list[tuple[int, coff.Symbol, int, int]]) -> None:
        data = bytearray(image.read(start, size))
        for offset, _, _, value in fields:
            struct.pack_into("<I", data, offset, value)
        section, anchor = object_.sections[at - 1], anchor_of(object_, at)
        section.data, section.size, section.lines = bytes(data), size, []
        section.relocations = [coff.Relocation(offset, symbol, kind) for offset, symbol, kind, _ in fields]
        anchor.aux = struct.pack("<IH", size, len(fields)) + bytes(6) + anchor.aux[PARENT:]

    fill(number, part.start, part.end - part.start, [(site - part.start, leads[to][0], kind, leads[to][1]) for site, kind, to in sites])
    for table, at in zip(tables_, owned):
        size = object_.sections[at - 1].size
        inside = [(place, image.dword(table + place) - image.base) for place in range(0, size, 4)]
        fill(at, table, size, [(place, function, coff.DIR32, to - part.start) for place, to in inside if to in part])
        ranges.append(Range(part.object, ".rdata", table, table + size, None))
    keep = {anchor_of(object_, number), function}
    object_.symbols = [symbol for symbol in object_.symbols if symbol.section != number or symbol in keep]
    behind = object_.symbols.index(function) + 1
    object_.symbols[behind:behind] = new
    return ranges


def insert(names: Names, dropped: Placeholder, before: int) -> None:
    """A dropped function in front of the section `before`. LINK loads what an object needs in the order of its names, and in a C object
    these stand behind the first function that has them."""
    object_ = names.object
    place = object_.symbols.index(anchor_of(object_, before)) if before <= len(object_.sections) else len(object_.symbols)
    for symbol in object_.symbols:
        if symbol.storage == coff.STATIC and symbol.aux and symbol.section > 0 and (owner := parent(symbol)) >= before:
            symbol.aux = symbol.aux[:PARENT] + struct.pack("<H", owner + 1) + symbol.aux[PARENT + 2:]
    for symbol in object_.symbols:
        symbol.section += symbol.section >= before
    section = coff.Section(".text", stand_ins.FLAGS[".text"] | coff.COMDAT, b"", dropped.size)
    anchor = coff.Symbol(".text", 0, before, 0, coff.STATIC)
    group = [anchor, coff.Symbol(dropped.name, 0, before, coff.FUNCTION_TYPE, coff.EXTERNAL)]
    object_.sections.insert(before - 1, section)
    leads = [names.target(int(text, 16), group) if text.startswith("0x") else (names.symbol(text, group), 0) for text in dropped.needs]
    placeholders.fill(section, dropped.relocations, leads, anchor)
    anchor.aux = placeholders.about(section)
    first = [symbol for symbol in dict.fromkeys(symbol for symbol, _ in leads)
             if symbol in object_.symbols[place:] and symbol.section == 0 and not symbol.common]
    object_.symbols = [*object_.symbols[:place], *group, *first, *(symbol for symbol in object_.symbols[place:] if symbol not in first)]


def rebuild(unit: str, functions: list[stand_ins.Piece], image: Pe) -> Rebuilt:
    path = cc.BASE / f"{unit}.obj"
    if not path.is_file():
        raise SystemExit(f"[link] {path} is missing: homm4 build --fast {unit}")
    object_ = coff.Coff.read(path)
    names, cuts = Names(unit, object_, image), []
    functions = [part._replace(function=names.called(part.start)) if isinstance(part, Range) else part for part in functions]
    for part in functions:
        if isinstance(part, Range):
            number = section_of(object_, part.function)
            if not number:
                raise SystemExit(f"[link] {unit}: the source has no {part.function}")
            if not is_exact(object_.sections[number - 1], image, part):
                cuts += cut(names, image, part)
    before = len(object_.sections) + 1
    for part in reversed(functions):
        if isinstance(part, Range):
            before = section_of(object_, part.function)
        elif not section_of(object_, part.name):
            insert(names, part, before)
    return Rebuilt(path.name, object_.write(), cuts)


@cache
def objects() -> list[Rebuilt]:
    """The objects of haw32m.lib in the maker's order."""
    image, code = Pe(VIEW), {part.object: part for part in stand_ins.ranges()["haw32m"] if part.section == ".text"}
    return [rebuild(unit, stand_ins.by_function(code[str(number)]) if str(number) in code else [], image)
            for number, unit in enumerate(tables.smartheap_units(), 1)]
