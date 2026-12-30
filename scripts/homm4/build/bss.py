"""homm4.build.bss - where the original has the uninitialized variables of each object: the rows of config/exact/bss.tsv.

    f of ours      mov eax, [a + 4]         the object names `a` and holds the 4
    f there        mov eax, [0x81dddc]      so `a` stands at 0x81ddd8 there

    ours           | a . . . . . . . | b . . . | c |          the unit's own variables, in one section
    there      d | | b . . . | c | . . . | a . . . . . . . | e          a row for each one whose offset is another one
                   ^ start                                     ^ the next thing: how long the section is

Every function and table of ours that has a place in the original says so for each variable that it refers to, whatever the variables
of our image stand at. What nothing refers to that LINK kept, like the static of a function that nobody calls, has no place there that
anything could show: it gets no row and keeps its offset, even if another variable stands there now.

A section begins where LINK's rule puts it, behind the one in front of it and at a multiple of its alignment. Where that leaves a
choice, it is the one with which the most variables keep their offsets. If the next section does not follow then, this one has another
length in the original, and a row says which one. More than the alignment explains is another order of variables without a place, whose
names or guards are not the original's (a byte in front of a class of 8 takes 8), or a variable that ours lacks, in this unit or in one of
those behind it that have none in ours.

LINK places the common variables of all objects behind the sections, what it meets last first. Their rows give the number that each
has among those of its object.
"""
from __future__ import annotations

import struct
from collections import Counter, defaultdict
from collections.abc import Iterator
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build.beside import Name
from homm4.build.in_order import round_up
from homm4.build.laid import Laid
from homm4.census.link_order import in_order
from homm4.compile import cc
from homm4.core import coff, exact_link
from homm4.core.exact_link import COMMON, OWN, WHOLE

PLACED = "<common>"             # LINK's map has this as the object of a common variable
COLUMNS = ["rva", "unit", "section", "name", "place", "was"]


class Variable(NamedTuple):
    name: str
    offset: int
    size: int                   # at least: up to the next one in ours, without what can be there to align that one
    there: int | None


class Piece(NamedTuple):
    """What LINK puts into .bss as a whole."""
    unit: str
    size: int
    align: int
    there: int | None           # where the original has it; of a unit's own variables the first one
    variables: list[Variable]   # empty for what is no unit's own


class Finding(NamedTuple):
    unit: str
    text: str


class Variables:
    def __init__(self, laid: Laid):
        self.laid, self.images, self.base = laid, laid.beside.images, laid.theirs.base
        self.findings: list[Finding] = []
        self.crossed: dict[str, list[str]] = {}         # unit -> the variables that leave the order of ours; the others only make room
        self.places = self.by_fields()
        self.home = {symbol.name: symbol.object for symbol in self.images.symbols if not symbol.static}
        pieces = list(self.pieces())
        #: (unit, variable) of what nothing refers to
        self.unnamed = [(piece.unit, variable.name) for piece in pieces for variable in piece.variables if variable.there is None]
        self.rows = [*self.own_rows(pieces), *self.common_rows()]

    def lines(self) -> Iterator[str]:
        yield (f"bss: {len(self.unnamed)} variables of {len({unit for unit, _ in self.unnamed})} units have no place there, since nothing "
               "that LINK kept refers to them")
        for finding in self.findings:
            yield f"bss: {finding.unit}: {finding.text}"

    def find(self, unit: str, text: str) -> None:
        self.findings.append(Finding(unit, text))

    def by_fields(self) -> dict[Name, int]:
        """Whatever is referred to -> where the original has it. In our image two variables can have one address, if the table has put one
        where another one without a place stands: the object says which of them is meant."""
        votes, sides = defaultdict(Counter), (self.laid.theirs, self.laid.ours)
        for here, (_, section) in self.laid.beside.mine.sections.items():
            places = self.laid.places.get(here) or {self.laid.data.moved.get(here)} - {None}
            for fixup in section.relocations if places else ():
                if fixup.kind != coff.DIR32:
                    continue
                inside, = struct.unpack_from("<i", section.data, fixup.offset)
                for there in places:
                    place, target = (side.dword(at + fixup.offset) - side.base - inside for side, at in zip(sides, (there, here)))
                    names = self.laid.beside.mine.names.get(target, ())
                    for name in [name for name in names if name[1] == model.plain(fixup.symbol.name)] or names:
                        votes[name][place] += 1
        return {name: places.most_common(1)[0][0] for name, places in votes.items()}

    def cross(self, unit: str, line: list[tuple[str, int]]) -> None:
        """`line`: variables in the order of ours, with their places there."""
        stay = in_order([place for _, place in line]) if line else ()
        if gone := [name for at, (name, _) in enumerate(line) if at not in stay]:
            self.crossed[unit] = [*self.crossed.get(unit, ()), *gone]

    def there(self, unit: str, symbol: coff.Symbol) -> int | None:
        return self.places.get((unit if symbol.storage == coff.STATIC else "-", model.plain(symbol.name)))

    # the variables of the units themselves

    def pieces(self) -> Iterator[Piece]:
        """The sections of the units in the order of LINK, and behind them the first one of the libraries."""
        units = set(self.laid.data.units)
        for unit in self.laid.data.units:
            path = next((path for folder in (self.images.objects, self.images.folder) if (path := folder / f"{unit}.obj").is_file()), None)
            if path is None:
                continue
            object_ = coff.Coff.read(path)              # its sections stand in the order that LINK had
            for number, section in enumerate(object_.sections, 1):
                if not section.flags & coff.UNINITIALIZED or not section.size:
                    continue
                if not section.once:
                    yield self.own(unit)
                elif symbol := next((symbol for symbol in object_.defined(number) if self.home.get(symbol.name) == unit), None):
                    yield Piece(unit, section.size, section.align, self.there(unit, symbol), [])
        libraries = [(there, part) for here, there in self.laid.data.moved.items() if (part := self.laid.data.parts[here]).name == OWN
                     and part.unit not in units]
        for there, part in sorted(libraries)[:1]:
            yield Piece(part.unit, part.size, part.align, there, [])

    def own(self, unit: str) -> Piece:
        """A unit's own variables, with the offsets that the compiler gave them."""
        path = cc.BASE / f"{unit}.obj"
        object_ = coff.Coff.read(path if path.is_file() else self.images.folder / f"{unit}.obj")
        number, named = exact_link.own_variables(object_)
        section, ends = object_.sections[number - 1], [symbol.value for symbol in named.values()][1:]
        ends = [*(end + 1 - min(section.align, end & -end) for end in ends), section.size]
        found = [Variable(name, symbol.value, max(1, end - symbol.value), self.there(unit, symbol))
                 for (name, symbol), end in zip(named.items(), ends)]
        return Piece(unit, section.size, section.align,
                     min((variable.there for variable in found if variable.there is not None), default=None), found)

    def own_rows(self, pieces: list[Piece]) -> Iterator[tuple]:
        start = full = end = pieces[0].there or 0 if pieces else 0      # of the piece in front: its place there, up to where the
        for last, piece in zip([None, *pieces], pieces):                # original is known to need it, and its end if it is as long as ours
            wanted = place = round_up(end, piece.align)
            if piece.there is not None:
                place = self.start(piece, full, wanted) if piece.variables else piece.there
            crooked, nearest = place % piece.align, end
            if last and place != wanted and (crooked or not last.variables):
                self.find(piece.unit, f"its section stands at {place + self.base:#x} there, and LINK's rule gives {wanted + self.base:#x}"
                          + (f": no multiple of {piece.align}, so the original has smaller variables" if crooked else ""))
            elif place != wanted:
                nearest = min(max(place - piece.align + 1, end), place)         # of the ends that lead there
                if nearest < full or place - wanted >= piece.align:
                    behind, where = ("", "") if piece.unit == last.unit else (
                        f" of {piece.unit}", ", in one of the two or in a unit between them")
                    order = "another order of the variables without a place, or " \
                        if any(variable.there is None for variable in (*last.variables, *piece.variables)) else ""
                    self.find(last.unit, f"{place - full:,} bytes stand there from {full + self.base:#x} on, between its last variable and "
                              f"the next section{behind}, and {wanted - full:,} in ours: {order}a variable that ours lacks{where}")
            if last and last.variables and nearest - start != last.size:
                yield f"{start:#x}", last.unit, OWN, WHOLE, f"{nearest - start:#x}", f"{last.size:#x}"
            for variable in () if crooked else piece.variables:
                if variable.there not in (None, place + variable.offset):
                    yield (f"{variable.there:#x}", piece.unit, OWN, variable.name, f"{variable.there - place:#x}", f"{variable.offset:#x}")
            known = [variable for variable in piece.variables if variable.there is not None]
            self.cross(piece.unit, [(variable.name, variable.there) for variable in known])
            start, full = place, max((variable.there + variable.size for variable in known), default=place + piece.size)
            end = max(full, place + piece.size)

    @staticmethod
    def start(piece: Piece, full: int, wanted: int) -> int:
        """Where a unit's own variables begin there: where LINK's rule puts them, if those without a place can fill what is in front of
        the first one that has one, and else where the fewest move."""
        known = Counter(variable.there - variable.offset for variable in piece.variables if variable.there is not None)
        nameless = sum(variable.size for variable in piece.variables if variable.there is None)
        if 0 <= piece.there - wanted < nameless + piece.align:
            return wanted
        choice = range(round_up(full, piece.align), piece.there + 1, piece.align)
        return max(choice, key=lambda place: (known[place], -abs(place - wanted)), default=piece.there)

    # the common ones

    def common_rows(self) -> Iterator[tuple]:
        """A name that a library defines is no common variable any more: LINK takes the definition."""
        met: set[str] = set()
        for unit in self.laid.data.units:
            path = cc.BASE / f"{unit}.obj"
            if not path.is_file():
                continue
            line = exact_link.common_variables(coff.Coff.read(path))
            mine = {name: there for name, symbol in line.items()
                    if name not in met and self.home.get(symbol.name) == PLACED and (there := self.there(unit, symbol)) is not None}
            met |= line.keys()
            self.cross(unit, [*reversed(mine.items())])
            order = {name: at for at, name in enumerate(line)}
            for name, at in zip(sorted(mine, key=mine.get, reverse=True), sorted(order[name] for name in mine)):
                if order[name] != at:
                    yield f"{mine[name]:#x}", unit, COMMON, name, at, order[name]
