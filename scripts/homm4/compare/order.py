"""homm4 order - the functions of our objects in their order, against the order in the executable.

    homm4 order                one line for each unit that differs, then the sums by cause
    homm4 order UNIT...        every function that differs, with the cause and where it stands on both sides
    homm4 order --states ...   declarations that put type information and thunks into order, for the last step of the link
                               (homm4.vc6.order_states)

LINK copies the functions of an object one behind the other, and takes an inline function from the first object that
holds it. So the interval of a unit in the executable is the order in which the original object had its functions,
without the inline ones that an earlier object had already.

VC6 compiles, each time, the first definition in the source that is needed and not compiled yet. An ordinary function is
needed from the start; a static, inline or template function only when compiled code refers to it (a call that was not
expanded, an address, a virtual table, an exception funclet):

    source:   inline a   f (calls b)   static b   g (calls a)
    object:   f   b   g   a

    cause            meaning
    definition       an ordinary function: its definition stands in another place of our source
    first user       a static or inline function that another function needs first, here and there
    read order       the same first user: our compiler read the bodies in another order (headers, members, templates)
    no user there    ours is static or inline, but nothing in front of it needs it in the executable: it was ordinary, or
                     its user was a function that nobody called, which LINK dropped and our source lacks
    thunk            an adjustor of a virtual function. They end an object, in an order that depends on the addresses of
                     the classes in the compiler's memory. One more `extern int x;` in front, or a name of another
                     length, gives another order: it says that something in front differs, and not what. So a unit that
                     differs in nothing else has nothing left to correct. A virtual function that only adjustors name
                     stands behind the first of its own, so it moves with them
    missing          the unit's interval has a function that our object lacks
    too early        our object needs an inline function out of line that the executable first has in a later unit
    folded           the same, but folds.tsv has the address: several functions share it, and which of the equal copies stays is
                     LINK's choice. A unit with nothing else agrees
    initializers     our object has another number of static initializers

It reads the objects of the last build and compiles nothing.
"""
from __future__ import annotations

import argparse
import re
import struct
from bisect import bisect_left
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from typing import NamedTuple

from homm4 import model
from homm4.census.link_order import initializers
from homm4.compare import normalize
from homm4.core import coff, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import sources
from homm4.delink.targets import FUNCLETS

#: The selection of a COMDAT that LINK takes from the first object: an inline function. Ordinary ones allow no second copy.
ANY = 2
CAUSES = ("definition", "first user", "read order", "no user there", "thunk", "missing", "too early", "folded", "initializers")
#: The access of a member in the name of an adjustor: ?f@c@@WBA@AEXXZ, ?f@c@@$4PPPPPPPM@A@AEXXZ.
N = r"(?:[0-9]|[A-P]+@)"
THUNK = re.compile(rf"@@(?:[GOW]{N}|\$[0-5]{N}{N})[AB][AEG]")


class Body(NamedTuple):
    """A function of our object, in the object's order."""
    name: str
    kind: str                   # ordinary, static, inline
    rva: int | None
    folded: bool                # LINK kept another function of the same bytes; which one says nothing about the order
    needs: frozenset[int]       # the functions of the executable that it refers to


class Finding(NamedTuple):
    cause: str
    kind: str
    first: int
    rva: int                    # of the last of `count` functions that moved together
    name: str
    text: str
    count: int


class Retail:
    """Which functions each function of the executable needs."""

    def __init__(self):
        self.image = Pe(VIEW)
        self.starts = [function.rva for function in tables.functions()]
        self.sizes = {function.rva: function.size for function in tables.functions()}
        self.funclets = defaultdict(list)
        for row in tsv.read(FUNCLETS):
            self.funclets[int(row["owner"], 16)].append((int(row["rva"], 16), int(row["size"], 16)))
        self.fields = tables.relocs()
        self.folds = {(rva, model.plain(name)) for rva, name in tables.folds()}

    def virtual(self, at: int) -> list[int]:
        """The functions of the virtual table at `at`; none if there is no table. Its locator stands in front of it."""
        section, found = self.image.section_at(at), []
        if section is None or section.name != ".rdata" or at < section.rva + 4 or at % 4:
            return []
        locator = self.image.section_at(self.image.dword(at - 4) - self.image.base)
        while locator and locator.name == ".rdata" and at + 4 <= section.end \
                and (rva := self.image.dword(at) - self.image.base) in self.sizes:
            found.append(rva)
            at += 4
        return found

    @cache
    def needs(self, rva: int) -> frozenset[int]:
        found = set()
        for start, size in [(rva, self.sizes[rva]), *self.funclets[rva]]:
            code = self.image.read(start, size)
            for at in range(size - 4):
                if code[at] in (0xE8, 0xE9):
                    found.add(start + at + 5 + struct.unpack_from("<i", code, at + 1)[0])
            for site in self.fields[bisect_left(self.fields, start):bisect_left(self.fields, start + size)]:
                place = self.image.dword(site) - self.image.base
                found.update([place, *self.virtual(place)])
        return frozenset(found & self.sizes.keys() - {rva})

    @cache
    def in_data(self) -> frozenset[int]:
        """The functions whose address stands in .data or .rdata outside of the virtual tables."""
        found = set()
        for name in (".rdata", ".data"):
            section, inside = self.image.section(name), False
            words = struct.unpack(f"<{section.stored // 4}I", self.image.read(section.rva, section.stored // 4 * 4))
            for before, word in zip((0, *words), words):
                locator = self.image.section_at(before - self.image.base) if before >= self.image.base else None
                is_function = word - self.image.base in self.sizes
                inside = is_function and (inside or locator is not None and locator.name == ".rdata")
                if is_function and not inside:
                    found.add(word - self.image.base)
        return frozenset(found)


@cache
def retail() -> Retail:
    return Retail()


def bodies(comparison: normalize.Comparison) -> list[Body]:
    """The functions of our object in its order."""
    object_ = comparison.ours.object
    selection = {symbol.section: symbol.aux[14] for symbol in object_.symbols
                 if symbol.section > 0 and symbol.storage == coff.STATIC and symbol.aux
                 and symbol.name == object_.sections[symbol.section - 1].name}
    owned = defaultdict(list)           # function's section -> the sections of its funclets and exception tables
    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.section in selection and selection[symbol.section] == 5:
            owned[int.from_bytes(symbol.aux[12:14], "little")].append(symbol.section)
    functions = {symbol for symbol in object_.symbols if symbol.type == coff.FUNCTION_TYPE}

    def needs(number: int) -> frozenset[int]:
        found, seen, open_ = set(), set(), [number, *owned[number]]
        while open_:
            at = open_.pop()
            if at in seen:
                continue
            seen.add(at)
            for fixup in object_.sections[at - 1].relocations:
                symbol = fixup.symbol
                if (rva := comparison.address(symbol)) is not None and (symbol in functions or symbol.section == 0):
                    found.add(rva)
                if symbol.name.startswith("??_7") and symbol.section > 0:
                    open_.append(symbol.section)
        return frozenset(found)

    result = []
    for ours in sorted(comparison.ours.functions, key=lambda ours: (ours.symbol.section, ours.symbol.value)):
        symbol = ours.symbol
        kind = "static" if symbol.storage == coff.STATIC else "inline" if selection.get(symbol.section) == ANY else "ordinary"
        rva = comparison.address(symbol)
        result.append(Body(symbol.name, kind, rva, (rva, model.plain(symbol.name)) in retail().folds,
                           needs(symbol.section) - {rva}))
    return result


def in_place(found: list[Body]) -> set[int]:
    """The addresses that stay: a rising sequence with as many ordinary functions as possible, then as many others."""
    best: list[tuple[int, int]] = []            # weight, index of the one before
    for at, body in enumerate(found):
        before = max(((best[i][0], i) for i in range(at) if found[i].rva < body.rva), default=(0, -1))
        best.append((before[0] + (1000 if body.kind == "ordinary" else 1), before[1]))
    kept, at = set(), max(range(len(best)), key=lambda i: best[i][0], default=-1)
    while at >= 0:
        kept.add(found[at].rva)
        at = best[at][1]
    return kept


def copy_in_place(rva: int, ours: list[Body], kept: set[int]) -> bool:
    """LINK kept one of several functions of the same bytes. Whether any of them stands between the neighbours that stay."""
    at = {body.rva: place for place, body in enumerate(ours) if body.rva in kept and not body.folded}
    low = max((at[other] for other in kept if other < rva), default=-1)
    high = min((at[other] for other in kept if other > rva), default=len(ours))
    return any(body.rva == rva and low < place < high for place, body in enumerate(ours))


def moved(unit: str, comparison: normalize.Comparison, ours: list[Body]) -> list[Finding]:
    """The functions that both sides have and that stand elsewhere. Neighbours that move together are one finding."""
    there, theirs = retail(), sorted(comparison.theirs)
    placed = [body for body in ours if body.rva in comparison.theirs and not body.folded]
    rank = {rva: at for at, rva in enumerate(sorted(body.rva for body in placed))}
    # Of a function with another copy in this unit, either copy may be the one in the executable: it moves no other one.
    several = {body.rva for body in ours if body.folded}
    kept, found = in_place([body for body in placed if body.rva not in several]), []

    def title(rva: int | None) -> str:
        return "nothing" if rva is None else f"{rva + there.image.base:#x} {comparison.title(rva)}"

    before, last = None, None               # the body in front of this one, and the place of the last one that moved
    for body in placed:
        user = next((rva for rva in theirs[:bisect_left(theirs, body.rva)] if body.rva in there.needs(rva)), None)
        ours_user = next((other for other in ours[:ours.index(body)] if body.rva in other.needs), None)
        thunk = THUNK.search(body.name)
        cause = "definition" if body.kind == "ordinary" else "thunk" if thunk else "read order"
        text = f"there behind {title(theirs[theirs.index(body.rva) - 1])}, here behind {title(before)}"
        if not thunk and body.kind != "ordinary" and (user is None) != (ours_user is None) or not thunk and ours_user and ours_user.rva != user:
            known = ours_user is not None and ours_user.rva in rank
            if user is None and known and ours_user.rva not in several and body.rva not in there.in_data():
                cause, text = "no user there", f"here {title(ours_user.rva)} is in front of it and needs it"
            elif body.rva not in kept and body.kind != "ordinary":
                chance = ours_user and user is not None and THUNK.search(ours_user.name) and THUNK.search(comparison.title(user))
                cause, text = "thunk" if chance else "first user", f"needed first there by {title(user)}, here by " + (
                    title(ours_user.rva) if known else f"{ours_user.name}, which the executable lacks" if ours_user else "nothing")
        if body.rva in several and copy_in_place(body.rva, ours, kept):
            before = body.rva
            continue
        if body.rva not in kept or cause == "no user there":
            place = (cause, rank[body.rva])
            if last is not None and place == (last[0], last[1] + 1) and before == found[-1].rva:
                found[-1] = found[-1]._replace(rva=body.rva, count=found[-1].count + 1)
            else:
                found.append(Finding(cause, body.kind, body.rva, body.rva, body.name, text, 1))
            last = place
        before = body.rva
    return found


def check(unit: str) -> tuple[str, int, list[Finding]]:
    """(unit, functions of its interval, what differs)"""
    there = retail()
    comparison = normalize.of(unit, there.image)
    ours = bodies(comparison)
    found, present = moved(unit, comparison, ours), {body.rva for body in ours}
    end = max(comparison.theirs, default=0)
    shared = {rva for rva, _ in there.folds}
    for rva in sorted(comparison.theirs.keys() - present):
        found.append(Finding("missing", "-", rva, rva, comparison.title(rva), f"{there.sizes[rva]:#x} bytes", 1))
    for body in ours:
        if body.kind == "inline" and body.rva is not None and body.rva > end and not body.folded:
            users = [other.name for other in ours if body.rva in other.needs]
            cause = "folded" if body.rva in shared else "too early"
            found.append(Finding(cause, body.kind, body.rva, body.rva, body.name, f"the executable has it in "
                                 f"{tables.unit_of(body.rva)}; needed here by {', '.join(users[:3]) or 'nothing'}", 1))
    count = sum(len(section.relocations) for section in comparison.ours.object.sections if section.name == ".CRT$XCU")
    wanted = sum(1 for rva in initializers(there.image) if rva in comparison.theirs)
    if count != wanted:
        found.append(Finding("initializers", "-", 0, 0, unit, f"{count}, the executable has {wanted}", 1))
    return unit, len(comparison.theirs), found


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 order", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*", help="show its functions")
    named = parser.parse_args(argv).unit
    if strangers := [unit for unit in named if unit not in sources()]:
        raise SystemExit(f"[order] config/units.toml has no unit {', '.join(strangers)}")
    units = named or [unit.unit for unit in tables.link_order() if unit.unit in sources()]
    with ProcessPoolExecutor(min(8, len(units))) as pool:
        results = list(pool.map(check, units, chunksize=max(1, len(units) // 100)))
    total = Counter()
    if not named:
        print(f"{'unit':<34}{'functions':>10}" + "".join(f"{cause:>16}" for cause in CAUSES))
    for unit, size, found in results:
        causes = Counter(finding.cause for finding in found)
        total += causes
        if named:
            print(f"[order] {unit}: {size} functions, " + (", ".join(f"{count} {cause}" for cause, count in causes.items())
                                                          or "all in their place"))
            for finding in sorted(found, key=lambda finding: (CAUSES.index(finding.cause), finding.first)):
                more = f" and the {finding.count - 1} behind it" if finding.count > 1 else ""
                print(f"  {finding.cause:<15} {finding.kind:<9} {finding.first + 0x400000:#x} {finding.name}{more}\n"
                      f"  {'':<15} {finding.text}")
        elif found:
            print(f"{unit:<34}{size:>10}" + "".join(f"{causes[cause] or '-':>16}" for cause in CAUSES))
    causes = [{finding.cause for finding in found} - {"folded"} for *_, found in results]
    print(f"[order] {len(results)} units, {sum(size for _, size, _ in results):,} functions; {causes.count(set())} units agree, "
          f"{causes.count({'thunk'})} more differ only in their thunks, which is chance; "
          + ", ".join(f"{total[cause]} {cause}" for cause in CAUSES))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
