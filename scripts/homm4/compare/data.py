"""homm4 data - .rdata, .data and .bss of our objects against the executable: contents and order.

    homm4 data                 one line for each unit that differs, then the sums by cause and by kind
    homm4 data UNIT...         everything that differs, with the address, the cause and both sides

Nothing names most data, so an address comes from what refers to it:

    our function        mov eax, _k_table     push ??_C@_04@gold@      a pair with its relocations at the same offsets
    the executable      mov eax, 0x9a1234     push 0x9b5678            gives both addresses
                                 |
                                 v
    our _k_table        | 5 | ??_C@_03@ore@ |                          and each pointer inside gives the next one:
    at 0x9a1234         | 5 | 0x9b5680      |                          strings, virtual tables, type information
                                 |
                                 v
    a name of symbol_names.tsv, where nothing refers to it

LINK copies the sections of an object one behind the other. A string, a real number, a virtual table and type information have a
section of their own, taken from the first object that holds it and dropped if nothing refers to it; the variables of a source
share one in each of .rdata, .data and .bss, and LINK keeps it whole. So a variable that nothing refers to, like k_pi in most
units, lies with the others of its section, and a section of such variables fills the gap between its neighbours, or it has no
address:

    ours             | table of actor |  k_pi  | table of adv_altar |
    the executable   | table of actor | 3.1415 | table of adv_altar |      the same length and the same bytes

    cause       meaning
    contents    the executable has other bytes there
    pointer     it points to something else there; in a virtual table: another function, often an override that we lack
    variable    a variable stands at another place among those of its source
    order       a section stands between others of the same object
    object      the executable has the section in another object, because an earlier object of theirs or of ours needed it too
    missing     the executable has data there and we have none
    unplaced    we have data that nothing gives an address: its user is not exact, or was never written like this

It reads the objects of the last build and compiles nothing. `homm4 order` compares the functions.
"""
from __future__ import annotations

import argparse
import struct
from bisect import bisect_left
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from typing import NamedTuple

from homm4 import model
from homm4.census.link_order import in_order
from homm4.compare import normalize
from homm4.core import coff, tables
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import sources

SECTIONS = (".rdata", ".rdata$r", ".data", ".bss")
CAUSES = ("contents", "pointer", "variable", "order", "object", "missing", "unplaced")
#: How the names of data begin that the compiler makes itself.
KINDS = (("??_C@", "string"), ("__real@", "real number"), ("??_7", "virtual table"), ("??_8", "virtual bases"),
         ("??_R", "type information"))
#: The selection of a COMDAT section that allows no second copy.
ONLY = 1


class Field(NamedTuple):
    """A pointer in our data."""
    offset: int
    name: str
    rva: int | None             # of what it points to, with what is added to it
    function: bool


class Piece(NamedTuple):
    """A section of ours, or one variable of a section that they share."""
    unit: str
    section: str
    number: int                 # of the section in the object
    offset: int                 # in the section
    size: int
    name: str
    shared: bool
    once: bool                  # LINK takes it from the first object that has it
    align: int
    rva: int | None
    data: bytes                 # empty in .bss
    fields: tuple[Field, ...]

    @property
    def kind(self) -> str:
        return next((kind for start, kind in KINDS if self.name.startswith(start)), "variable")

    @property
    def end(self) -> int:
        return self.rva + self.size


class Body(NamedTuple):
    """A function of ours without an address. LINK may have kept an equal one."""
    data: bytes
    fields: tuple[tuple[int, int, int | None], ...]     # offset, kind, RVA of what it refers to


class Finding(NamedTuple):
    cause: str
    piece: Piece
    text: str
    size: int


@cache
def image() -> Pe:
    return Pe(VIEW)


def dword(data: bytes, at: int) -> int:
    return struct.unpack_from("<i", data, at)[0]


class Places:
    """Where the executable has the data of one object."""

    def __init__(self, comparison: normalize.Comparison):
        self.object, self.comparison = comparison.ours.object, comparison
        self.data = {number for number, section in enumerate(self.object.sections, 1) if section.name in SECTIONS}
        self.symbols = defaultdict(list)
        for symbol in self.object.symbols:
            if symbol.section in self.data and symbol.storage in (coff.EXTERNAL, coff.STATIC) \
                    and not (symbol.aux and symbol.name == self.object.sections[symbol.section - 1].name):
                self.symbols[symbol.section].append(symbol)
        for symbols in self.symbols.values():
            symbols.sort(key=lambda symbol: symbol.value)
        self.found: dict[coff.Symbol, int] = {}
        votes = defaultdict(Counter)
        for fixup, rva in comparison.aligned():
            votes[fixup.symbol][rva] += 1
        literals = {symbol.name: symbol for symbols in self.symbols.values() for symbol in symbols}
        for rva, (name, addend) in comparison.constants.items():
            if name in literals:
                votes[literals[name]][rva - addend] += 1
        for symbol, places in votes.items():
            self.settle(symbol, places.most_common(1)[0][0])
        for symbol in literals.values():
            if (rva := comparison.address(symbol)) is not None:
                self.settle(symbol, rva)

    def end(self, symbol: coff.Symbol) -> int:
        """The offset behind the last byte of a variable."""
        return next((other.value for other in self.symbols[symbol.section] if other.value > symbol.value),
                    self.object.sections[symbol.section - 1].size)

    def settle(self, symbol: coff.Symbol, rva: int) -> None:
        """Note an address, and follow the pointers there."""
        open_ = [(symbol, rva)]
        while open_:
            symbol, rva = open_.pop()
            if symbol in self.found or symbol.section not in self.data and not symbol.common:
                continue
            self.found[symbol] = rva
            if symbol.common:
                continue
            section = self.object.sections[symbol.section - 1]
            start = symbol.value if len(self.symbols[symbol.section]) > 1 else 0
            for fixup in section.relocations:
                if start <= fixup.offset < self.end(symbol) and fixup.symbol.section in self.data:
                    if (place := self.pointer(rva + fixup.offset - symbol.value)) is not None:
                        open_.append((fixup.symbol, place - dword(section.data, fixup.offset)))

    @staticmethod
    def pointer(at: int) -> int | None:
        """The address that the executable stores at `at`, if it is one of data."""
        section = image().section_at(at)
        if section is None or at + 4 > section.end:
            return None
        there = image().section_at(rva := image().dword(at) - image().base)
        return rva if there and there.name in (".rdata", ".data") else None

    def address(self, symbol: coff.Symbol) -> int | None:
        return self.found[symbol] if symbol in self.found else self.comparison.address(symbol)


def read(unit: str) -> tuple[list[Piece], dict[str, Body]]:
    """The data of a unit, and its functions that have no address."""
    comparison = normalize.of(unit, image())
    places, object_ = Places(comparison), comparison.ours.object
    selection = {symbol.section: symbol.aux[14] for symbol in object_.symbols if symbol.section > 0 and symbol.aux
                 and symbol.storage == coff.STATIC and symbol.name == object_.sections[symbol.section - 1].name}
    pieces = []
    for number in sorted(places.data):
        section, symbols = object_.sections[number - 1], places.symbols[number]
        alone = bool(section.flags & coff.COMDAT)
        fields = [Field(fixup.offset, fixup.symbol.name,
                        None if (rva := places.address(fixup.symbol)) is None else rva + dword(section.data, fixup.offset),
                        fixup.symbol.type == coff.FUNCTION_TYPE) for fixup in section.relocations]
        for symbol in symbols[:1] if alone else symbols:
            start, end = (0, section.size) if alone else (symbol.value, places.end(symbol))
            rva = places.found.get(symbol)
            pieces.append(Piece(unit, section.name, number, start, end - start, symbol.name, not alone,
                                alone and selection[number] != ONLY, 1 << (section.flags >> 20 & 15) - 1,
                                None if rva is None else rva - symbol.value + start, section.data[start:end],
                                tuple(field._replace(offset=field.offset - start) for field in fields
                                      if start <= field.offset < end)))
    bodies = {}
    for ours in comparison.ours.functions:
        if places.address(ours.symbol) is None:
            bodies[ours.symbol.name] = Body(ours.data, tuple(
                (fixup.offset, fixup.kind, None if (rva := places.address(fixup.symbol)) is None else rva + fixup.addend)
                for fixup in ours.fixups))
    return pieces, bodies


def equal(body: Body, rva: int) -> bool:
    """Whether the function at `rva` is this one, as far as we know what ours refers to."""
    there = bytearray(image().read(rva, len(body.data)))
    ours = bytearray(body.data)
    for offset, kind, target in body.fields:
        place = dword(there, offset) + (rva + offset + 4 if kind == coff.REL32 else -image().base)
        if target is not None and target != place:
            return False
        ours[offset:offset + 4] = there[offset:offset + 4]
    return ours == there


class Data:
    """All pieces that LINK would take, in its order."""

    def __init__(self, units: list[str]):
        with ProcessPoolExecutor(min(8, len(units))) as pool:
            results = list(pool.map(read, units, chunksize=max(1, len(units) // 100)))
        self.names = model.Names("", image())
        self.bodies: dict[str, Body] = {}
        self.pieces, taken = [], set()
        for pieces, bodies in results:
            self.bodies = bodies | self.bodies
            for piece in pieces:
                if not (piece.once and piece.name in taken):
                    self.pieces.append(piece)
                if piece.once:
                    taken.add(piece.name)
        self.rank = {unit: at for at, unit in enumerate(units)}
        self.findings: list[Finding] = []
        self.place()
        for piece in self.pieces:
            if piece.rva is None:
                self.note("unplaced", piece, "nothing gives its address")
            elif piece.data:
                self.contents(piece)
        for section in SECTIONS:
            placed = [piece for piece in self.pieces if piece.section == section and piece.rva is not None]
            self.order(placed)
            self.missing(placed)

    def place(self) -> None:
        """Give an address to the variables that nothing refers to."""
        for name in SECTIONS:
            sections = defaultdict(list)
            for at, piece in enumerate(self.pieces):
                if piece.section == name and (piece.shared or piece.rva is not None):
                    sections[self.rank[piece.unit], piece.number].append(at)
            starts = {}
            for key, members in sections.items():
                votes = Counter(self.pieces[at].rva - self.pieces[at].offset for at in members if self.pieces[at].rva is not None)
                if votes:
                    starts[key] = votes.most_common(1)[0][0]
                    self.put(members, starts[key])
            known = sorted(starts)
            borders = {known[at] for at in in_order([starts[key] for key in known])}     # what stands elsewhere is no neighbour
            end, open_ = None, []
            for key, members in sorted(sections.items()):
                if key in borders:
                    if end is not None:
                        self.fill(open_, end, starts[key], self.pieces[members[0]].align)
                    last = self.pieces[members[-1]]
                    end, open_ = starts[key] + last.offset + last.size, []
                elif key not in starts:
                    open_.append(members)

    def fill(self, sections: list[list[int]], low: int, high: int, align: int) -> None:
        """Lay sections one behind the other from `low` on, if they reach to `high` and the executable has the same bytes."""
        starts = []
        for members in sections:
            pieces = [self.pieces[at] for at in members]
            starts.append(low := -(-low // pieces[0].align) * pieces[0].align)
            if not all(self.agrees(piece, low + piece.offset) for piece in pieces):
                return
            low += pieces[-1].offset + pieces[-1].size
        if 0 <= high - low < align:
            for members, start in zip(sections, starts):
                self.put(members, start)

    def put(self, members: list[int], start: int) -> None:
        for at in members:
            piece = self.pieces[at]
            if piece.rva is None:
                self.pieces[at] = piece._replace(rva=start + piece.offset)

    @staticmethod
    def agrees(piece: Piece, rva: int) -> bool:
        """Whether the executable has the bytes of a piece there, but for its pointers."""
        section = image().section_at(rva)
        if section is None or rva + piece.size > section.end:
            return False
        there, ours = bytearray(image().read(rva, len(piece.data))), bytearray(piece.data)
        for field in piece.fields:
            ours[field.offset:field.offset + 4] = there[field.offset:field.offset + 4]
        return ours == there

    def note(self, cause: str, piece: Piece, text: str, size: int | None = None) -> None:
        self.findings.append(Finding(cause, piece, text, piece.size if size is None else size))

    def title(self, rva: int) -> str:
        return f"{rva + image().base:#x} {self.names.main(rva) or ''}".rstrip()

    def contents(self, piece: Piece) -> None:
        section = image().section_at(piece.rva)
        if section is None or piece.end > section.end:
            self.note("contents", piece, "it would not fit into the section")
            return
        there, ours = bytearray(image().read(piece.rva, piece.size)), bytearray(piece.data)
        for field in piece.fields:
            target = dword(there, field.offset) - image().base
            if field.rva is None and field.function and field.name in self.bodies and target in image_functions():
                same = equal(self.bodies[field.name], target)
            else:
                same = field.rva is None or field.rva == target
            if not same:
                self.note("pointer", piece, f"+{field.offset:#x} there {self.title(target)}, here {field.name}", 4)
            ours[field.offset:field.offset + 4] = there[field.offset:field.offset + 4]
        if ours != there:
            wrong = [at for at in range(piece.size) if ours[at] != there[at]]
            low, high = wrong[0] // 4 * 4, wrong[0] // 4 * 4 + 16
            text = f"+{low:#x} there {there[low:high].hex(' ', 4)}, here {ours[low:high].hex(' ', 4)}"
            self.note("contents", piece, text, len(wrong))

    def order(self, pieces: list[Piece]) -> None:
        """What does not stand where LINK would put it."""
        shared, sections = defaultdict(list), []
        for piece in pieces:
            if piece.shared:
                shared[piece.unit, piece.number].append(piece)
            else:
                sections.append((piece.rva, piece))
        for (unit, number), variables in shared.items():
            start = Counter(piece.rva - piece.offset for piece in variables).most_common(1)[0][0]
            sections.append((start, variables[0]))
            for piece in variables:
                if piece.rva - piece.offset != start:
                    self.note("variable", piece, f"+{piece.rva - start:#x} there, +{piece.offset:#x} here")
        sections.sort(key=lambda item: (self.rank[item[1].unit], item[1].number))
        first = {rva: piece for rva, piece in reversed(sections)}      # LINK folds equal constants, too
        sections = [(rva, piece) for rva, piece in sections if first[rva] is piece]
        places = [sections[at][0] for at in sorted(in_order([rva for rva, _ in sections]))]
        kept = set(places)
        for rva, piece in sections:
            if rva not in kept:
                at = bisect_left(places, rva)
                near = [first[places[other]] for other in (at - 1, at) if 0 <= other < len(places)]
                inside = piece.unit in {other.unit for other in near} or \
                    len(near) == 2 and self.rank[near[0].unit] < self.rank[piece.unit] < self.rank[near[1].unit]
                self.note("order" if inside else "object", piece, "there behind " + (
                    near[0].name if inside else f"{near[0].name} of {near[0].unit}"))

    def missing(self, pieces: list[Piece]) -> None:
        """What stands between our pieces in the executable. Behind the last one is the data of the libraries."""
        end, before, home = None, None, {".rdata$r": ".rdata", ".bss": ".data"}.get(pieces[0].section, pieces[0].section)
        for piece in sorted((piece for piece in pieces if image().section_at(piece.rva).name == home),
                            key=lambda piece: (piece.rva, piece.end)):
            if end is not None and piece.rva - end >= piece.align:
                there = image().read(end, piece.rva - end)
                at = next((at for at, byte in enumerate(there) if byte), None)
                self.findings.append(Finding("missing", before._replace(rva=end, name=f"behind {before.name}"), "there zeros"
                                             if at is None else f"there +{at // 4 * 4:#x} {there[at // 4 * 4:][:16].hex(' ', 4)}",
                                             piece.rva - end))
            if end is None or piece.end > end:
                end, before = piece.end, piece


@cache
def image_functions() -> frozenset[int]:
    return frozenset(function.rva for function in tables.functions())


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 data", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*", help="show its data")
    named = parser.parse_args(argv).unit
    if strangers := [unit for unit in named if unit not in sources()]:
        raise SystemExit(f"[data] config/units.toml has no unit {', '.join(strangers)}")
    found = Data([unit.unit for unit in tables.link_order() if unit.unit in sources()])
    units = defaultdict(list)
    for finding in found.findings:
        units[finding.piece.unit].append(finding)
    if named:
        for unit in named:
            print(f"[data] {unit}: {sum(1 for piece in found.pieces if piece.unit == unit)} pieces, "
                  + (", ".join(f"{count} {cause}" for cause, count in Counter(f.cause for f in units[unit]).items())
                     or "all agree"))
            for cause, piece, text, size in sorted(units[unit], key=lambda f: (CAUSES.index(f.cause), f.piece.rva or 0)):
                place = "-" if piece.rva is None else f"{piece.rva + image().base:#x}"
                print(f"  {cause:<9} {piece.section:<8} {place:<9} {size:>5} {piece.name}\n  {'':<9} {text}")
        return 0
    print(f"{'unit':<34}" + "".join(f"{cause:>10}" for cause in CAUSES))
    for unit in found.rank:
        if units[unit]:
            count = Counter(finding.cause for finding in units[unit])
            print(f"{unit:<34}" + "".join(f"{count[cause] or '-':>10}" for cause in CAUSES))
    shown = [cause for cause in CAUSES if cause != "missing"]
    print(f"\n{'section':<10}{'kind':<18}{'pieces':>8}{'bytes':>9}{'agree':>8}" + "".join(f"{cause:>10}" for cause in shown))
    wrong, count = defaultdict(set), Counter()
    for finding in found.findings:
        if finding.cause != "missing":
            key = finding.piece.section, finding.piece.kind
            wrong[key].add((finding.piece.unit, finding.piece.number, finding.piece.offset))
            count[*key, finding.cause] += 1
    for key in sorted({(piece.section, piece.kind) for piece in found.pieces},
                      key=lambda key: (SECTIONS.index(key[0]), key[1])):
        pieces = [piece for piece in found.pieces if (piece.section, piece.kind) == key]
        print(f"{key[0]:<10}{key[1]:<18}{len(pieces):>8,}{sum(piece.size for piece in pieces):>9,}"
              f"{len(pieces) - len(wrong[key]):>8,}"
              + "".join(f"{count[*key, cause] or '-':>10}" for cause in shown))
    for section in SECTIONS:
        gaps = [finding for finding in found.findings if finding.cause == "missing" and finding.piece.section == section]
        print(f"[data] {section}: {sum(finding.size for finding in gaps):,} bytes in {len(gaps)} places are missing")
    print(f"[data] {len(found.rank)} units, {len(found.pieces):,} pieces; "
          f"{sum(1 for unit in found.rank if not units[unit])} units agree; "
          + ", ".join(f"{sum(1 for finding in found.findings if finding.cause == cause)} {cause}" for cause in CAUSES))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
