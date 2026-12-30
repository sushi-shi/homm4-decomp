"""homm4.build.steps - where .text of the linked program gets out of step with the original, and why.

LINK copies functions one behind the other and the cleanups of their exceptions behind all of them, in the same order. Something that
is too long, missing or in another place moves everything behind it:

    there   | f | g | h |     | f's | g's | h's |         steady    f and h, in the same order on both sides
    here    | f | h | k | g | | f's | h's | k's | g's |   moved     g: 1 step where it is missing and 1 where it is, together 0
            <- functions ---> <- cleanups ------------>   step      each place between two steady things where the distance changes

    cause       meaning
    length      the same function, and its code or its switch tables have another length
    filler      the same function and length, but not the same distance to the next one, and nothing came or went between them
    order       a function stands at another place of its unit (`homm4 order`)
    thunk       the same for an adjustor of a virtual function, or for a function that stands behind the first of its adjustors;
                also an adjustor that LINK did not merge, for the order of the adjustors is in its checksum
    fold        LINK kept another of several equal functions
    object      an inline function stands in another object, because an earlier one needed it there or here
    missing     we have no function of its names
    ours only   the executable has none of its names
    library     a member of a library stands at another place, or has another length

A cleanup has the cause of its function. What a cause does is reckoned, not linked: `alone` is how much of .text would stand at its
address if only the steps of this cause were gone, `without` if they were the only ones left. A right length can change LINK's
choice among equal functions, so `fold` also holds what follows from other causes.
"""
from __future__ import annotations

import struct
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from collections.abc import Container, Iterator
from functools import cached_property
from typing import NamedTuple

from homm4.build import stingray
from homm4.census.link_order import in_order
from homm4.compare.order import THUNK
from homm4.core import image, tables, tsv
from homm4.core.pe import Pe
from homm4.delink.targets import FUNCLETS

CAUSES = ("length", "filler", "order", "thunk", "fold", "object", "missing", "ours only", "library")


class Item(NamedTuple):
    """A function, or all cleanups of one."""
    rva: int
    span: int                   # up to the next item
    size: int                   # without the filler, 0 if it is not known
    function: int               # itself, or the function of the cleanups


class Part(NamedTuple):
    """What an item adds to a step."""
    cause: str
    change: int
    there: Item | None
    here: Item | None


class Step(NamedTuple):
    before: Item                # the last steady item in front, there
    after: Item                 # the next one
    change: int
    parts: list[Part]


def spans(starts: dict[int, tuple[int, int]], end: int) -> list[Item]:
    """`starts` is RVA -> (size, function)."""
    places = sorted(starts)
    return [Item(rva, after - rva, *starts[rva]) for rva, after in zip(places, [*places[1:], end])]


def jump_target(program: Pe, item: Item) -> int | None:
    """Where the last instruction of an adjustor jumps to."""
    code = program.read(item.rva, item.size)
    jump = code.rfind(b"\xe9", 0, len(code) - 4)
    return None if jump < 0 else item.rva + jump + 5 + struct.unpack_from("<i", code, jump + 1)[0]


class Walk:
    def __init__(self, beside):
        """`beside` is homm4.build.beside.Beside: which function there is which one in ours."""
        self.beside, self.images = beside, beside.images
        self.library_start = next(unit.start for unit in tables.link_order() if unit.lib != "-")
        self.staged = [] if image.IS_GAME else [part for part in stingray.apart(stingray.parts(), beside.theirs)
                                                if part.name.startswith(".text") and not part.once]
        self.pairs: dict[int, int] = {}         # RVA there -> in ours, of functions and of cleanups
        self.there = self.their_items()
        self.here = self.our_items()
        self.steady = self.keep_steady()

    def their_items(self) -> list[Item]:
        """All functions, but of a library only those that have a place in ours: the others are labels and filler."""
        starts = {function.rva: (function.size, function.rva) for function in tables.functions()
                  if function.rva < self.library_start or function.rva in self.beside.place}
        cleanups = defaultdict(list)
        for row in tsv.read(FUNCLETS):
            cleanups[int(row["owner"], 16)].append((int(row["rva"], 16), int(row["size"], 16)))
        for function, rows in cleanups.items():
            first, last = min(rows), max(rows)
            starts[first[0]] = last[0] + last[1] - first[0], function
        self.cleanups = {function: sorted(rva for rva, _ in rows) for function, rows in cleanups.items()}
        for part in self.staged:                # the bytes are the original's, and its functions have no names: each stretch is one item
            starts = {rva: item for rva, item in starts.items() if rva not in part} | {part.start: (part.end - part.start, part.start)}
        return spans(starts, self.beside.theirs.text.end)

    def staged_places(self) -> Iterator[tuple[stingray.Part, int]]:
        """Each stretch that stingray.py took from the original, and where it stands in ours: as what of it has a name says."""
        for part in self.staged:
            known = (self.beside.place, self.beside.known)
            votes = Counter(there[rva] - rva for there in known for rva in there if rva in part)
            if votes:
                yield part, part.start + votes.most_common(1)[0][0]

    def our_items(self) -> list[Item]:
        """The functions of LINK's map. Of a library the map also has labels inside functions, so only what lies beside one there."""
        text, placed = self.beside.ours.text, dict(self.beside.mine.placed)
        homes, place = self.images.home, self.beside.place
        edge = self.edge()
        self.library = min((rva for rva in homes if rva >= edge), default=edge)
        starts = {rva: (placed.get(rva, rva) - rva, rva) for rva in homes if rva < self.library}
        taken = set()
        for item in self.there:
            if item.rva == item.function and (at := place.get(item.rva)) is not None and at not in taken and self.beside.ours.in_text(at):
                self.pairs[item.rva] = at
                taken.add(at)
                starts.setdefault(at, (0, at))
        self.band = max(starts)                 # the cleanups stand behind the last function
        for function, rvas in self.cleanups.items():
            votes = Counter(self.beside.known[rva] - rva for rva in rvas if rva in self.beside.known)
            at = rvas[0] + votes.most_common(1)[0][0] if votes else self.our_cleanups(self.pairs.get(function))
            if at is not None and at not in taken:
                self.pairs[rvas[0]] = at
                taken.add(at)
                starts[at] = placed.get(at, at) - at, self.pairs.get(function, 0)
        for at, end in placed.items():
            if text.end > at > self.band and at not in starts:
                starts[at] = end - at, 0
        for part, at in self.staged_places():
            size = part.end - part.start
            starts = {rva: item for rva, item in starts.items() if not at <= rva < at + size} | {at: (size, at)}
            self.pairs = {rva: here for rva, here in self.pairs.items() if rva not in part} | {part.start: at}
        return spans(starts, text.end)

    def our_cleanups(self, function: int | None) -> int | None:
        """The cleanups of a function of ours whose code differs, by the handler that its first instructions name."""
        mine, ours = self.beside.mine, self.beside.ours
        for site in mine.sites[bisect_left(mine.sites, function):bisect_left(mine.sites, function + 0x40)] if function else ():
            target = ours.dword(site) - ours.base
            at = bisect_right(mine.placed, (target, 1 << 32)) - 1
            if ours.in_text(target) and target > self.band and target < mine.placed[at][1]:
                return mine.placed[at][0]
        return None

    def edge(self) -> int:
        """Where the libraries begin in ours."""
        # Follow the first paired library function in the selected image. With
        # no pair the map can still tell us where the source objects end.
        here = self.beside.place
        for rva in sorted(here):
            if rva >= self.library_start and self.beside.ours.in_text(here[rva]):
                return here[rva]
        libraries = {unit.unit for unit in tables.link_order() if unit.lib != "-"}
        return min((at for at, home in self.images.home.items() if home in libraries), default=self.beside.ours.text.end)

    def keep_steady(self) -> list[tuple[Item, Item]]:
        """The longest row in the same order on both sides. Where two things changed places either could be the one that moved:

            there   | f | merged |          `f` is steady and `merged` moved, since LINK's choice can put it anywhere
            here    | merged | f |
        """
        there, here = ({item.rva: item for item in items} for items in (self.there, self.here))
        pairs = [(there[rva], here[at]) for rva, at in sorted(self.pairs.items()) if rva in there and at in here]
        fixed = [pair for pair in pairs if self.cause(pair[0]) not in ("fold", "thunk")]
        if fixed:
            fixed = [fixed[index] for index in sorted(in_order([ours.rva for _, ours in fixed]))]
        ends, between = [ours.rva for _, ours in fixed], defaultdict(list)
        starts = [theirs.rva for theirs, _ in fixed]
        for theirs, ours in pairs:
            at = bisect_left(starts, theirs.rva)
            if (at == len(starts) or starts[at] != theirs.rva) and bisect_left(ends, ours.rva) == at:
                between[at].append((theirs, ours))
        for rows in between.values():
            fixed += (rows[index] for index in in_order([ours.rva for _, ours in rows]))
        return sorted(fixed)

    @cached_property
    def steps(self) -> list[Step]:
        """Every place where the distance changes, or where something stands that is not steady."""
        found, uneven = [], None                # the last cause that left the functions of a library off their place in 16 bytes
        back = {at: rva for rva, at in self.pairs.items()}
        lists = [[item.rva for item in items] for items in (self.there, self.here)]
        for (theirs, ours), (after, our_after) in zip(self.steady, self.steady[1:]):
            parts = [self.length(theirs, ours)] if theirs.span != ours.span else []
            for item in self.there[bisect_right(lists[0], theirs.rva):bisect_left(lists[0], after.rva)]:
                parts.append(Part(self.cause(item), -item.span, item, None))
            for item in self.here[bisect_right(lists[1], ours.rva):bisect_left(lists[1], our_after.rva)]:
                parts.append(Part(self.our_cause(item, back.get(item.rva)), item.span, None, item))
            if parts and parts[0].cause == "filler" and len(parts) > 1:
                parts[0] = parts[0]._replace(cause=parts[1].cause)      # it changed because something else came or went behind it
            elif parts and parts[0].cause == "filler" and uneven:
                parts[0] = parts[0]._replace(cause=uneven)              # or further in front, where nothing aligns the functions
            uneven = next((part.cause for part in reversed(parts) if part.change % 16), uneven)
            if parts:
                found.append(Step(theirs, after, sum(part.change for part in parts), parts))
        return found

    def length(self, theirs: Item, ours: Item) -> Part:
        same = theirs.size == ours.size or theirs.rva == theirs.function \
            and self.beside.compare(theirs.rva, ours.rva, theirs.size)[0]
        return Part("filler" if same else "library" if theirs.function >= self.library_start else "length", ours.span - theirs.span, theirs, ours)

    def cause(self, item: Item) -> str:
        """Why something of the original stands at another place in ours, or not at all."""
        function, images = item.function, self.images
        ours = self.beside.place.get(function)
        if ours is None:
            return "missing"
        names = [name for _, name in images.names[function]]
        if len(names) > 1 or ours in images.folded:
            return "fold"
        if function >= self.library_start:
            return "library"
        if any(THUNK.search(name) for name in names) or self.follows_adjustor(function):
            return "thunk"
        return "order" if images.home.get(ours) == tables.unit_of(function) else "object"

    def our_cause(self, item: Item, there: int | None) -> str:
        back = self.images.back.get(item.function) or [rva for rva in [there] if rva is not None]
        if there is None and self.jumps_to_merged(item):
            return "thunk"
        if not back:
            return "library" if item.function >= self.library else "ours only"
        return self.cause(item._replace(function=min(back)))

    def follows_adjustor(self, function: int) -> bool:
        """Whether it stands there behind an adjustor of its own, because nothing in front of that needed it: it goes where that goes."""
        at = bisect_left(self.there, function, key=lambda item: item.rva) - 1
        return at >= 0 and jump_target(self.beside.theirs, self.there[at]) == function \
            and any(THUNK.search(name) for _, name in self.images.names[self.there[at].rva])

    def jumps_to_merged(self, item: Item) -> bool:
        """Whether it is an adjustor of a function that LINK merged there. Then its own equals are merged there, too, and here only the
        checksum keeps them apart: that of the first adjustor to name a function in its object also counts a name behind it."""
        return bool(THUNK.search(self.images.titles.get(item.function, ""))) and any(
            len(self.images.names[rva]) > 1 for rva in self.images.back.get(jump_target(self.beside.ours, item), ()))

    def in_place(self, gone: Container[str]) -> int:
        """How many bytes of the original would stand at their address if the steps of these causes were gone."""
        shift = total = 0
        parts = {step.before.rva: step.parts for step in self.steps}
        for theirs, _ in self.steady:
            total += 0 if shift else theirs.span
            for part in parts.get(theirs.rva, ()):
                if part.cause not in gone:
                    shift += part.change
                elif part.here is None and not shift:
                    total += part.there.span
        return total

    def title(self, item: Item, there: bool) -> str:
        names = [name for _, name in self.images.names[item.function]] if there else [self.images.titles.get(item.function, "?")]
        return ("cleanups of " if item.rva != item.function else "") + (names[0] if names else "?")

    def list_steps(self, count: int, causes: Container[str]) -> Iterator[str]:
        """The first steps that have one of these causes, each with all its parts."""
        base, moved = self.beside.theirs.base, 0
        yield f"{'address':>10}{'change':>10}{'moved':>10}  what stands in front of it"
        for step in self.steps:
            moved += step.change
            if not any(part.cause in causes for part in step.parts):
                continue
            if not count:
                yield f"[link-diff] more follow from {step.after.rva + base:#x} on"
                return
            count -= 1
            yield f"{step.after.rva + base:>#10x}{step.change:>+#10x}{moved:>+#10x}  {tables.unit_of(step.before.function)}"
            for part in step.parts:
                item = part.there or part.here
                other = "" if part.there and part.here else self.other_place(part)
                yield (f"  {part.cause:<10}{part.change:>+#8x}  {f'{item.rva + base:#x} ' if part.there else ''}"
                       f"{self.title(item, part.there is not None)}{other}")

    def other_place(self, part: Part) -> str:
        """Where the other program has what stands only here or only there."""
        if part.there:
            at = self.beside.place.get(part.there.function)
            return ": we have none" if at is None else f": ours stands in {self.images.home.get(at, '?')}"
        back = self.images.back.get(part.here.function)
        return f": there in {tables.unit_of(min(back))}, {min(back) + self.beside.theirs.base:#x}" if back else ""

    def summary(self) -> Iterator[str]:
        """What each cause does, and in which order it pays to repair them."""
        size, base = self.beside.theirs.text.size, self.beside.theirs.base
        parts = defaultdict(list)
        for step in self.steps:
            for part in step.parts:
                parts[part.cause].append((step, part))

        def share(gone: Container[str]) -> str:
            return f"{100 * self.in_place(gone) / size:.1f}%"

        yield (f"{'cause':<11}{'steps':>7}{'functions':>11}{'cleanups':>10}{'bytes':>9}{'sum':>8}{'first step':>12}"
               f"{'alone gone':>12}{'alone left':>12}")
        for cause in (cause for cause in CAUSES if cause in parts):
            rows = parts[cause]
            cleanups = sum((item := part.there or part.here).rva != item.function for _, part in rows)
            yield (f"{cause:<11}{len({step.before for step, _ in rows}):>7,}{len(rows) - cleanups:>11,}{cleanups:>10,}"
                   f"{sum(abs(part.change) for _, part in rows):>9,}{sum(part.change for _, part in rows):>+8,}"
                   f"{rows[0][0].after.rva + base:>#12x}{share({cause}):>12}{share(set(CAUSES) - {cause}):>12}")
        gone, order = set(), []
        while left := [cause for cause in CAUSES if cause in parts and cause not in gone]:
            best = max(left, key=lambda cause: self.in_place(gone | {cause}))
            gone.add(best)
            order.append(f"{best} {share(gone)}")
        yield f"[link-diff] at its address: {share(())} of .text; with one cause after the other gone: {', '.join(order)}"
