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

Where the sections do not fit into the gap, one of ours has a variable too many or too few. Then each variable for itself takes the
last place in the gap that has its bytes.

    cause       meaning
    contents    the executable has other bytes there
    pointer     it points to something else there; in a virtual table: another function, often an override that we lack
    unknown     it points to something without an address there, and no contents or body shows whether it is ours
    section     it stands in another section there: .data for .rdata is a table that is not const, .rdata for a string is a named
                array and no literal
    variable    a variable stands at another place among those of its source
    order       a section stands between others of the same object
    object      the executable has the section in another object, because an earlier object of theirs or of ours needed it too
    missing     the executable has data there that its functions refer to, and we have none
    unread      the same, but no function of the game refers to it: a table with more rows than ours, or a variable that nobody
                reads. No other command shows it, and here a table at the very end escapes: the libraries' data follows
    unplaced    we have data that nothing gives an address: its user is not exact, or was never written like this

The records of `throw` are compared, too: with them an exact function throws what the same object describes.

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
#: The records of `throw`; those of the exception handlers stand in this section, too, and belong to their functions.
THROWS = ".xdata$x"
THROW = ("__TI", "__CTA", "__CT")
CAUSES = ("contents", "pointer", "unknown", "section", "variable", "order", "object", "missing", "unread", "unplaced")
#: How the names of data begin that the compiler makes itself.
KINDS = (("??_C@", "string"), ("__real@", "real number"), ("??_7", "virtual table"), ("??_8", "virtual bases"),
         ("??_R", "type information"), *((start, "throw record") for start in THROW))
#: The selection of a COMDAT section that allows no second copy.
ONLY = 1


class Field(NamedTuple):
    """A pointer in our data."""
    offset: int
    name: str
    rva: int | None             # of what it points to, with what is added to it
    doubts: tuple = ()          # what nothing proves: a sentence, or (name, RVA) of a function that another object may have; the
                                # RVA is None where only the whole tree gives the pointer itself an address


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


class Finding(NamedTuple):
    cause: str
    piece: Piece
    text: str
    size: int


@cache
def image() -> Pe:
    return Pe(VIEW)


@cache
def sizes() -> dict[int, int]:
    """The functions of the executable."""
    return {function.rva: function.size for function in tables.functions()}


def shape(data: bytes, fields: list[int]) -> tuple[int, bytes]:
    """The size and the first bytes in front of any reference: enough to look only at few functions."""
    return len(data), data[:min([4, *fields])]


@cache
def by_shape() -> dict[tuple[int, bytes], list[int]]:
    result = defaultdict(list)
    for rva, size in sizes().items():
        for length in range(min(size, 4) + 1):
            result[size, image().read(rva, length)].append(rva)
    return result


@cache
def stored() -> int:
    """The end of .data proper. The zeros up to the end of the page may be of .bss."""
    data = next(section for section in image().sections if section.name == ".data")
    return data.rva + len(image().read(data.rva, data.raw_size).rstrip(b"\0"))


def is_home(section: str, rva: int) -> bool:
    """Whether the executable has a section of this name at `rva`, as far as that shows."""
    there = image().section_at(rva).name
    if section == ".bss":
        return there == ".data" and rva >= stored()
    if section == ".data":
        return there == ".data" and rva < image().section_at(rva).rva + image().section_at(rva).raw_size
    return there == ".rdata"


def dword(data: bytes, at: int) -> int:
    return struct.unpack_from("<i", data, at)[0]


class Places:
    """Where the executable has the data of one object."""

    def __init__(self, comparison: normalize.Comparison):
        self.object, self.comparison = comparison.ours.object, comparison
        throws = {symbol.section for symbol in self.object.symbols if symbol.name.startswith(THROW)}
        self.data = {number for number, section in enumerate(self.object.sections, 1)
                     if section.name in SECTIONS or section.name == THROWS and number in throws}
        self.functions = {ours.symbol.name: ours for ours in comparison.ours.functions}
        self.first: dict[coff.Symbol, int] = {}     # what only a pointer gives an address -> where that pointer stands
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
                if start <= fixup.offset < self.end(symbol) and (fixup.symbol.section in self.data or fixup.symbol.common):
                    if (place := self.pointer(at := rva + fixup.offset - symbol.value)) is not None:
                        if fixup.symbol not in self.found:
                            self.first.setdefault(fixup.symbol, at)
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

    def field(self, fixup: coff.Relocation, addend: int, at: int | None) -> Field:
        """A pointer of ours that the executable has at `at`."""
        symbol, rva = fixup.symbol, self.address(fixup.symbol)
        if at is None:
            return Field(fixup.offset, symbol.name, None, ((symbol.name, None),)) if rva is None else \
                Field(fixup.offset, symbol.name, rva + addend)
        if rva is not None:
            alone = self.first.get(symbol) == at and (symbol.common or self.object.sections[symbol.section - 1].name == ".bss")
            return Field(fixup.offset, symbol.name, rva + addend, ("only this pointer gives it an address",) if alone else ())
        there = image().dword(at) - image().base
        doubts = self.doubts(symbol, there - addend)
        if doubts is None:
            return Field(fixup.offset, symbol.name, None)
        return Field(fixup.offset, symbol.name, there, tuple(dict.fromkeys(doubts)))

    def doubts(self, symbol: coff.Symbol, rva: int, open_: tuple = ()) -> list | None:
        """What nothing proves if the function at `rva` is this one of ours, as in Field; None if it is another one."""
        weak = self.comparison.ours.weak.get(symbol.name)
        ours = self.functions.get(name := weak.name if weak else symbol.name)
        if ours is None:
            return [(name, rva)]
        if (symbol.name, rva) in open_:
            return []
        if sizes().get(rva) != len(ours.data):
            return None
        there, mine, result = image().read(rva, len(ours.data)), bytearray(ours.data), []
        for fixup in ours.fixups:
            mine[fixup.offset:fixup.offset + 4] = there[fixup.offset:fixup.offset + 4]
        if mine != there:
            return None
        for fixup in ours.fixups:
            target = fixup.symbol
            place = dword(there, fixup.offset) - fixup.addend + (
                rva + fixup.offset + 4 if fixup.kind == coff.REL32 else -image().base)
            known = rva + target.value - ours.symbol.value if target.section == ours.symbol.section else self.address(target)
            if known is not None:
                more = [] if known == place else None
            elif target.section > 0 and self.object.sections[target.section - 1].name == ".text$x":
                more = self.handler(ours, rva, target)
            elif target.type == coff.FUNCTION_TYPE or target.name in self.comparison.ours.weak:
                more = self.doubts(target, place, (*open_, (symbol.name, rva)))
            elif (content := self.comparison.ours.content(target)) and any(content):
                section = image().section_at(place)
                fits = section is not None and place + len(content) <= section.end
                more = [] if fits and content == image().read(place, len(content)) else None
            else:
                more = [f"{target.name} has no address"]
            if more is None:
                return None
            result += more
        return result

    def twins(self) -> dict[str, dict[int, list]]:
        """The functions without an address, and every function of the executable that is equal: LINK kept one of them."""
        return {name: {rva: doubts for rva in places if (doubts := self.doubts(ours.symbol, rva)) is not None}
                for name, ours in self.functions.items() if self.address(ours.symbol) is None
                and (places := by_shape().get(shape(ours.data, [fixup.offset for fixup in ours.fixups]), ()))}

    def handler(self, ours: normalize.Ours, rva: int, label: coff.Symbol) -> list[str] | None:
        self.comparison.theirs.setdefault(rva, normalize.Theirs(rva, image().read(rva, len(ours.data)), []))
        problem = self.comparison.other_handler(ours, rva, label)
        if problem and not problem.endswith(normalize.NAMELESS):
            return None
        return [problem] if problem else []

    def references(self) -> set[int]:
        """The data that the functions of the unit refer to. The end of a table counts as the table, where ours shows that."""
        aligned = {}
        for rva, ours in self.comparison.pairs.items():
            if [fixup[:2] for fixup in ours.fixups] == [fixup[:2] for fixup in self.comparison.theirs[rva].fixups]:
                aligned[rva] = ours.fixups
        return {place - (aligned[rva][at].addend if rva in aligned else 0) for rva, theirs in self.comparison.theirs.items()
                for at, (_, _, place, _) in enumerate(theirs.fixups) if not image().in_text(place)}


def read(unit: str) -> tuple[list[Piece], set[int], dict[str, dict[int, list]]]:
    """The data of a unit, what the executable's functions of the unit refer to, and `Places.twins`."""
    comparison = normalize.of(unit, image())
    places, object_ = Places(comparison), comparison.ours.object
    selection = {symbol.section: symbol.aux[14] for symbol in object_.symbols if symbol.section > 0 and symbol.aux
                 and symbol.storage == coff.STATIC and symbol.name == object_.sections[symbol.section - 1].name}
    pieces = []
    for number in sorted(places.data):
        section, symbols = object_.sections[number - 1], places.symbols[number]
        alone = bool(section.flags & coff.COMDAT)
        for symbol in symbols[:1] if alone else symbols:
            start, end = (0, section.size) if alone else (symbol.value, places.end(symbol))
            rva = places.found.get(symbol)
            rva = None if rva is None else rva - symbol.value + start
            fields = [places.field(fixup, dword(section.data, fixup.offset), None if rva is None else rva + fixup.offset - start)
                      for fixup in section.relocations if start <= fixup.offset < end]
            pieces.append(Piece(unit, section.name, number, start, end - start, symbol.name, not alone,
                                alone and selection[number] != ONLY, 1 << (section.flags >> 20 & 15) - 1, rva,
                                section.data[start:end],
                                tuple(field._replace(offset=field.offset - start) for field in fields)))
    return pieces, places.references(), places.twins()


class Data:
    """All pieces that LINK would take, in its order."""

    def __init__(self, units: list[str]):
        with ProcessPoolExecutor(min(8, len(units))) as pool:
            results = list(pool.map(read, units, chunksize=max(1, len(units) // 100)))
        self.names = model.Names("", image())
        self.pieces, taken = [], set()
        self.read = sorted(set().union(*(references for _, references, _ in results)))
        self.twins: dict[str, dict[int, list]] = {}
        for pieces, _, twins in results:
            self.twins = twins | self.twins
            for piece in pieces:
                if not (piece.once and piece.name in taken):
                    self.pieces.append(piece)
                if piece.once:
                    taken.add(piece.name)
        self.rank = {unit: at for at, unit in enumerate(units)}
        self.findings: list[Finding] = []
        for members, start in self.place():
            self.put(members, start, sure=False)
        for piece in self.pieces:
            if piece.rva is None:
                self.note("unplaced", piece, "nothing gives its address")
                continue
            if not is_home(piece.section, piece.rva):
                self.note("section", piece, f"in {image().section_at(piece.rva).name} there"
                          + (", behind the variables with a value" if piece.section == ".data" else ""))
            if piece.data:
                self.contents(piece)
        for section in SECTIONS:
            placed = [piece for piece in self.pieces if piece.section == section and piece.rva is not None
                      and is_home(section, piece.rva)]
            self.order(placed)
            self.missing(section)

    def place(self) -> list[tuple[list[int], int]]:
        """Give an address to the variables that nothing refers to. The sections whose place is known, for what remains."""
        result = []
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
                    result.append((members, starts[key]))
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
        self.place_alone()
        return result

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

    def put(self, members: list[int], start: int, sure: bool = True) -> None:
        for at in members:
            piece = self.pieces[at]
            if piece.rva is None and (not sure or self.agrees(piece, start + piece.offset)):
                self.pieces[at] = piece._replace(rva=start + piece.offset)

    def place_alone(self) -> None:
        """Give an address to single variables of the sections that do not fit into their gap.

        In a gap stand the variables of the units behind the first piece up to that of the second one, the last ones at its end.
        """
        for section in (".rdata", ".data"):
            loose = defaultdict(list)
            for at, piece in enumerate(self.pieces):
                if piece.section == section and piece.rva is None and piece.shared and any(piece.data) and not piece.fields:
                    loose[self.rank[piece.unit]].append(at)
            for before, after in list(self.gaps(section)):
                end = after.rva
                for rank in range(self.rank[after.unit], self.rank[before.unit] - 1, -1):
                    for at in [at for at in reversed(loose[rank]) if self.pieces[at].rva is None]:
                        piece = self.pieces[at]
                        step = 1 if piece.size % 4 else 4
                        place = (end - piece.size) // step * step
                        while place >= before.end and not any(image().read(place + piece.size, end - place - piece.size)):
                            if image().read(place, piece.size) == piece.data:
                                self.pieces[at], end = piece._replace(rva=place), place
                                break
                            place -= step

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

    def doubts(self, open_: tuple, seen: frozenset = frozenset()) -> list[str] | None:
        """The doubts that the other objects leave; None if a function is another one."""
        result = []
        for doubt in open_:
            if isinstance(doubt, str):
                result.append(doubt)
            elif doubt[0] not in self.twins:
                result.append(f"{doubt[0]} has no address, and no object has a body of it")
            elif doubt not in seen:
                if (doubts := self.twins[doubt[0]].get(doubt[1])) is None:
                    return None
                if (more := self.doubts(doubts, seen | {doubt})) is None:
                    return None
                result += more
        return list(dict.fromkeys(result))

    def contents(self, piece: Piece) -> None:
        section = image().section_at(piece.rva)
        if section is None or piece.end > section.end:
            self.note("contents", piece, "it would not fit into the section")
            return
        there, ours = bytearray(image().read(piece.rva, piece.size)), bytearray(piece.data)
        for field in piece.fields:
            target = dword(there, field.offset) - image().base
            text = f"+{field.offset:#x} there {self.title(target)}, here {field.name}"
            doubts = self.doubts(tuple((doubt[0], target) if doubt[1:] == (None,) else doubt for doubt in field.doubts))
            if doubts is None or field.rva != target and (field.rva is not None or not doubts):
                self.note("pointer", piece, text, 4)
            elif doubts and model.plain(self.names.main(target) or "") != model.plain(field.name):
                self.note("unknown", piece, f"{text}: " + "; ".join(doubts), 4)
            ours[field.offset:field.offset + 4] = there[field.offset:field.offset + 4]
        if ours != there:
            wrong = [at for at in range(piece.size) if ours[at] != there[at]]
            low, high = wrong[0] // 4 * 4, wrong[0] // 4 * 4 + 16
            more = " (perhaps only the space behind our last value)" if not any(ours[low:]) and piece.size - low < 8 else ""
            text = f"+{low:#x} there {there[low:high].hex(' ', 4)}, here {ours[low:high].hex(' ', 4)}{more}"
            self.note("contents", piece, text, len(wrong))

    def gaps(self, section: str):
        """(piece, the next one) wherever something stands between them in the executable."""
        last = None
        for piece in sorted((piece for piece in self.pieces if piece.rva is not None and piece.section != THROWS and section == (
                piece.section if is_home(piece.section, piece.rva) else image().section_at(piece.rva).name)),
                            key=lambda piece: (piece.rva, piece.end)):
            if last is not None and (piece.rva - last.end >= piece.align or piece.rva > last.end and section != ".bss"
                                     and any(image().read(last.end, piece.rva - last.end))):
                yield last, piece
            if last is None or piece.end > last.end:
                last = piece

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

    def missing(self, section: str) -> None:
        """What stands between our pieces in the executable. Behind the last one is the data of the libraries."""
        for before, after in self.gaps(section):
            there = image().read(before.end, after.rva - before.end)
            text = "zeros"
            if any(there):
                start = (before.end + next(at for at, byte in enumerate(there) if byte)) // 4 * 4
                string = image().cstring(start, 40).decode("latin-1")
                text = repr(string) if string.isascii() and string.isprintable() and len(string) > 3 else \
                    image().read(start, min(16, after.rva - start)).hex(" ", 4)
                text = f"{start + image().base:#x} {text}"
            used = bisect_left(self.read, after.rva) > bisect_left(self.read, before.end)
            beside = before if before.shared else after     # the variables of an object stand in front of its other sections
            self.findings.append(Finding(
                "missing" if used else "unread", before._replace(
                    unit=beside.unit, rva=before.end, name=f"behind {before.name}"),
                f"there {text}, in front of {after.name}", len(there)))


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
    shown = [cause for cause in CAUSES if cause not in ("missing", "unread")]
    print(f"\n{'section':<10}{'kind':<18}{'pieces':>8}{'bytes':>9}{'agree':>8}" + "".join(f"{cause:>10}" for cause in shown))
    wrong, count = defaultdict(set), Counter()
    for finding in found.findings:
        if finding.cause in shown:
            key = finding.piece.section, finding.piece.kind
            wrong[key].add((finding.piece.unit, finding.piece.number, finding.piece.offset))
            count[*key, finding.cause] += 1
    for key in sorted({(piece.section, piece.kind) for piece in found.pieces},
                      key=lambda key: ((*SECTIONS, THROWS).index(key[0]), key[1])):
        pieces = [piece for piece in found.pieces if (piece.section, piece.kind) == key]
        print(f"{key[0]:<10}{key[1]:<18}{len(pieces):>8,}{sum(piece.size for piece in pieces):>9,}"
              f"{len(pieces) - len(wrong[key]):>8,}"
              + "".join(f"{count[*key, cause] or '-':>10}" for cause in shown))
    for section in SECTIONS:
        gaps = [[finding.size for finding in found.findings if finding.cause == cause and finding.piece.section == section]
                for cause in ("missing", "unread")]
        print(f"[data] {section}: {sum(gaps[0]):,} bytes in {len(gaps[0])} places are missing, {sum(gaps[1]):,} in {len(gaps[1])} "
              "that no function refers to")
    print(f"[data] {len(found.rank)} units, {len(found.pieces):,} pieces; "
          f"{sum(1 for unit in found.rank if not units[unit])} units agree; "
          + ", ".join(f"{sum(1 for finding in found.findings if finding.cause == cause)} {cause}" for cause in CAUSES))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
