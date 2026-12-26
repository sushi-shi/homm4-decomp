"""homm4.build.rebuilt - the objects of SmartHeap and Miles for LINK, from our source in vendor/smartheap-6.01 and vendor/miles-6.1c.

    vendor/smartheap-6.01/heap.c  --CL of Visual C++ 5.0-->  objdiff/base/heap.obj  --LIB-->  haw32m.lib  --LINK-->

That is all for an object whose functions are exact: LIB gets it as the compiler wrote it. In the others the original's bytes stand in
for each function that is not exact, with its exception table: CUT OUT, NOT RECONSTRUCTED. `homm4 link` names these functions.

    objdiff/base/heap.obj    | .data | .bss | .text MemPoolShrink | .text _shi_resizeVar          | ...
    in haw32m.lib            | .data | .bss | .text MemPoolShrink | .text of the original: 459 B  | ...

An object may say which compiler made it, in the symbol @comp.id, and LINK counts these numbers in the program's Rich header. Miles'
one object came from the compiler of the Processor Pack. Ours writes the same code, so the object gets the maker's number and nothing
else of it changes:

    vendor/miles-6.1c/cleanup.c  --CL-->  mss_cleanup.obj   @comp.id 10/8966   | .text MSS_auto_cleanup | .text MSS_cleanup |
                                          in mss32.lib      @comp.id 48/9044   | .text MSS_auto_cleanup | .text MSS_cleanup |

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
from homm4.build.stand_ins import Range
from homm4.compile import cc
from homm4.core import coff, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW

#: What a COMDAT section says of itself in the symbol table: where the number of the section stands that it belongs to, and how LINK
#: chooses.
PARENT, SELECTION, BELONGS = 12, 14, 5


class Rebuilt(NamedTuple):
    file: str
    data: bytes
    cut: list[Range]                        # what of it is the original's


class Names:
    """The symbols of one object by the addresses that the original's code refers to."""

    def __init__(self, library: str, unit: str, object_: coff.Coff, image: Pe):
        self.unit, self.object, self.slots = unit, object_, image.imports()
        self.known = {int(row["rva"], 16): row["name"] for row in tsv.read(model.OUTPUT)
                      if row["scope"] in ("-", unit) and row["kind"] != "fold"}
        self.data = sorted(rva for rva in self.known if any(rva in part for part in stand_ins.ranges()[library] if part.section != ".text"))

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


def stamp(object_: coff.Coff, compiler: tuple[int, int] | None) -> bool:
    """Give the object the number of the maker's compiler; whether it had another."""
    ours, theirs = [symbol for symbol in object_.symbols if symbol.name == stand_ins.COMPILER], stand_ins.identity(compiler)
    if [symbol.value for symbol in ours] == [symbol.value for symbol in theirs]:
        return False
    object_.symbols = [*theirs, *(symbol for symbol in object_.symbols if symbol not in ours)]
    return True


def rebuild(library: str, unit: str, functions: list[Range], compiler: tuple[int, int] | None, image: Pe) -> Rebuilt:
    path = cc.BASE / f"{unit}.obj"
    if not path.is_file():
        raise SystemExit(f"[link] {path} is missing: homm4 build --fast {unit}")
    data = path.read_bytes()
    object_ = coff.Coff.parse(data, unit)
    names, cuts, stamped = Names(library, unit, object_, image), [], stamp(object_, compiler)
    for part in functions:
        part = part._replace(function=names.called(part.start))
        number = section_of(object_, part.function)
        if not number:
            raise SystemExit(f"[link] {unit}: the source has no {part.function}")
        if not is_exact(object_.sections[number - 1], image, part):
            cuts += cut(names, image, part)
    return Rebuilt(path.name, object_.write() if cuts or stamped else data, cuts)


def functions_of(part: Range) -> list[Range]:
    """The sections of an object's code: each function reaches to the next one, with what the compiler filled up behind it."""
    starts = [function.rva for function in tables.functions() if function.rva in part]
    return [part._replace(start=start, end=end) for start, end in zip(starts, [*starts[1:], part.end])]


@cache
def objects(library: str) -> list[Rebuilt]:
    """The objects of haw32m.lib or mss32.lib in the maker's order."""
    image, parts = Pe(VIEW), stand_ins.ranges()[library]
    compilers = {part.object: part.compiler for part in parts}
    kept = {part.object: functions_of(part) for part in parts if part.section == ".text"}
    return [rebuild(library, unit, kept.get(str(number), []), compilers[str(number)], image)
            for number, unit in enumerate(tables.library_units(library), 1)]
