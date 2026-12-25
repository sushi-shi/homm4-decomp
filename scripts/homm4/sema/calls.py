"""homm4.sema.calls - our functions beside those of the debug build of 2002, place by place, and what a call can be that only 2002 has.

    source                          2002                                      ours, with the text of the helper
    if (hero->is_free()) f();       mov ecx,[ebp-8]; call is_free: 8          mov eax,[ebp-8]; cmp [eax+4],0

The map has the offset of each call and no name. What narrows it down, strongest first:

    lost        2002 has this inline function first in this object, so the unit calls it, and ours does not have it
    first use   a function that 2002 has first in a LATER object is not called here, nor one that no header of the unit declares
    distance    how far behind the call in front of it the function stands elsewhere: its object and its arguments are pushed there
    text        the statements of ours look like its body

    the debug objects (of this checkout, or of the main branch) --collect--> build/inlines-calls.bin, the distances of each function
    symbols/shapes.tsv, one debug object -----------------------------------> the places of a function, the functions that fit

Nothing here is compiled.
"""
from __future__ import annotations

import marshal
import re
from collections import Counter, defaultdict
from collections.abc import Collection
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass
from functools import cache

from homm4.build import debug_link
from homm4.cleanliness import scan
from homm4.compile import claims
from homm4.core import tables
from homm4.core.project import ROOT
from homm4.sema import brief, shape
from homm4.sema.function import source_map
from homm4.sema.shape import plain

DISTANCES = ROOT / "build/inlines-calls.bin"
SETTLED, DIFFERS, ALONE, UNKNOWN = STATES = ("equal to 2002", "differs from 2002", "not in 2002", "unknown")
#: Without a name in the map: what the compiler and <assert.h> call.
SPECIAL = {"__assert": "an assert", "__chkesp": "a virtual call, or one through a pointer (__chkesp stands behind it)"}
#: (bytes more there, our callee, what it was): the readers' findings. The first that fits is said.
SIGNS = (
    (6, r"\?\?[EF].*iterator@", "`iter++` there, `++iter` here"),
    (-6, r"\?\?[EF].*iterator@", "`++iter` there, `iter++` here"),
    (2, r"\?\?0\?\$t_counted_ptr@", "`= 0` at the counted pointer"),
    (3, "", "a store more, or a place of the frame beyond 0x80"),
    (-3, "", "a store less, or a place of the frame within 0x80"),
    (5, "", "the result of a call stored before it is used"),
    (6, "", "a named local: stored and loaded again"),
    (-6, "", "no named local: used at once"),
    (7, "", "`x = constant` in front of it"),
    (12, r"(?!__)", "a virtual call there: 12 bytes more and __chkesp behind it"),
    (9, "", "the result of `new`, or a pointer copied, kept in a local"),
)


@dataclass(frozen=True)
class Place:
    """Statements of ours that 2002 has otherwise."""
    line: int
    end: int
    here: tuple[tuple[int, str], ...]       # distance from the call in front, our callee ("" is the end of the function)
    there: tuple[int, ...]
    more: int

    def lacks(self) -> tuple[int, ...]:
        """The distances of the calls that only 2002 has. The last one of the place is ours, too."""
        return self.there[:-1] if len(self.there) > len(self.here) == 1 else ()

    def sign(self) -> str:
        if self.lacks():
            # An assert: its test, the pushes of the line and of two texts, the call, then 3 bytes for the stack. The test is all that the
            # release build drops. Of a call that returns bool it is always as long, of one that returns a pointer or a number, too.
            if self.more >= 0x1b and len(self.there) == 2 and self.there[0] >= 0x16:
                return "an assert"
            if self.more >= 0x1b and len(self.there) > 2 and (near := {0x1a, 0x1d} & set(self.there)):
                return f"assert(f()): the call {near.pop():#x} behind another one is __assert, that one returns bool"
            if self.more >= 0x1b and len(self.there) > 2 and (near := {0x15, 0x18} & set(self.there)):
                return f"perhaps assert(f() != 0): the call {near.pop():#x} behind another one is __assert"
            return ""
        if len(self.here) == len(self.there) == 1:
            return next((text for more, callee, text in SIGNS if self.more == more and re.match(callee, self.here[0][1])), "")
        return ""


@dataclass
class Debug:
    """A function of ours beside the debug build of 2002."""
    verdict: str
    more: int                       # bytes, there
    places: tuple[Place, ...]
    lines: frozenset[int]           # of our source, in those places
    one_call: tuple[tuple[int, int, str], ...] = ()     # lines where 2002 has one call and ours what this function calls
    calls: frozenset[str] = frozenset()

    @property
    def state(self) -> str:
        """Nothing was expanded in 2002: a function of the same size with its calls at the same places has lost no call, whichever
        object held the function first."""
        return SETTLED if self.verdict in (shape.EQUAL, shape.UNUSED) else DIFFERS if self.verdict in (shape.SIZE, shape.CALLS) else ALONE

    def settles(self, line: int, end: int) -> bool:
        """These lines have the length and the calls that they had in 2002: what they write out was written out then."""
        return self.state == SETTLED or self.state == DIFFERS and not self.differs(line, end)

    def differs(self, line: int, end: int) -> bool:
        return any(line <= one <= end for one in self.lines)

    def text(self) -> str:
        if self.state != DIFFERS:
            return self.state
        return f"2002: {self.more:+d}" if self.more else "2002: as long, other calls"


def beside(unit: str, files: Collection[str] | None = None) -> dict[tuple[str, int], Debug]:
    """(file, line of the opening brace) -> the comparison, of the functions in these files or in all. A file that has changed since the
    object was made is left out."""
    if (nearest := debug_link.nearest(unit)) is None:
        return {}
    object_, changed = shape.object_of(unit), nearest[1]
    where = {symbol.name: (str(path.relative_to(ROOT)), claims.brace(path, line)) for symbol, path, line in claims.functions(object_)
             if path and str(path.relative_to(ROOT)) not in changed}
    found, helpers = {}, defaultdict(list)
    for one in shape.compiled(object_):
        # a virtual function called through a pointer class is no sign of anything
        if one.name in where and any(not name.startswith(("__chkesp", "??B", "??C", "??D")) for name in shape.within(one)):
            helpers[shape.within(one)].append(one.name)
    for row in shape.rows(unit):
        if row.ours is None or row.name not in where or files is not None and where[row.name][0] not in files:
            continue
        lines, places, one_call = set(), [], []
        stretches = shape.apart(row)
        source = source_map(object_, row.name) if stretches else None
        if source:
            for one in stretches:
                own = {statement.line for statement in source.active_at(one.start)}
                own |= {statement.line for statement in source.statements if one.start < statement.offset < one.end}
                places.append(Place(min(own), max(own), one.here, one.there, one.more))
                lines |= own
            for start, end, names in shape.written_out(row, helpers):
                if (first := source.active_at(start)) and (last := source.active_at(end)):
                    one_call.append((first[0].line, last[0].line, names[0]))
        more = row.debug.sizes[-1] - row.ours.size if stretches and row.verdict == shape.SIZE else 0
        new = Debug(row.verdict, more, tuple(places), frozenset(lines), tuple(one_call), frozenset(plain(name) for _, name in row.ours.calls))
        old = found.get(where[row.name])
        # one instance of a template that is equal is enough, and one that 2002 has says more than one that it lacks
        if old is None or STATES.index(new.state) < STATES.index(old.state):
            found[where[row.name]] = new
    return found


# which function fits --------------------------------------------------------------------------------------------------------------

def distances(unit: str) -> tuple[str, dict[tuple[str, int], tuple[str, int, int]], dict[str, list[tuple[str, int]]]]:
    """(the unit, the state of each function in it with its places and those with more calls there, the calls of each function)."""
    if debug_link.nearest(unit) is None:
        return unit, {}, {}
    calls, object_ = {}, shape.object_of(unit)
    written = {symbol.name for symbol, path, _ in claims.functions(object_) if path}
    for one in shape.compiled(object_):
        if one.name not in written:                         # the compiler or its library made it
            continue
        starts = [0, *(at for at, _ in one.calls)]
        calls[plain(one.name)] = [(plain(name), at - start) for start, (at, name) in zip(starts, one.calls)]
    return unit, {place: (debug.state, len(debug.places), sum(bool(one.lacks()) for one in debug.places))
                  for place, debug in beside(unit).items()}, calls


def collect() -> dict[tuple[str, int], tuple[str, int, int, str]]:
    """Every function of the debug objects: its state, its places, those with more calls there, and the unit whose object says it. Writes
    the distances on the way."""
    states, seen, found = {}, set(), defaultdict(Counter)
    with ProcessPoolExecutor(scan.JOBS) as pool:
        for unit, own, calls in pool.map(distances, list(scan.units()), chunksize=4):
            for place, state in own.items():
                if place not in states or STATES.index(state[0]) < STATES.index(states[place][0]):
                    states[place] = (*state, unit)
            for caller in calls.keys() - seen:
                seen.add(caller)
                for name, distance in calls[caller]:
                    found[name][distance] += 1
    DISTANCES.write_bytes(marshal.dumps({name: dict(count) for name, count in found.items()}))
    return states


@cache
def by_distance() -> dict[int, list[tuple[str, int, int]]]:
    """Distance -> (function, how many of its calls stand so far behind the call in front, how many it has)."""
    if not DISTANCES.is_file():
        collect()
    found = defaultdict(list)
    for name, count in marshal.loads(DISTANCES.read_bytes()).items():
        for distance, times in count.items():
            found[distance].append((name, times, sum(count.values())))
    return dict(found)


def family(name: str) -> str:
    """The name without its types: every enum_incr is called alike, whatever it counts."""
    return match[0] if (match := re.match(r"\?*[\w$]+(?:@[\w?$]+)?", name)) else name


@cache
def families() -> dict[tuple[str, int], int]:
    """How many calls of a family stand so far behind the call in front; distance -1 counts all."""
    found = Counter()
    for distance, rows in by_distance().items():
        for name, times, _ in rows:
            found[family(name), distance] += times
            found[family(name), -1] += times
    return found


@dataclass(frozen=True)
class Names:
    """The functions that a unit can call."""
    lost: frozenset[str]            # inline, in this object in 2002 and not in ours
    ours: frozenset[str]            # that our object calls
    earlier: frozenset[str]         # that 2002 has in this object or in one before it


@cache
def names(unit: str) -> Names:
    order = {name: at for at, (name, _, _) in enumerate(tables.debug_units())}
    units, common = shape.debug_shapes()
    there = shape.original(unit)
    own, compiled = units.get(there, {}), shape.compiled(shape.object_of(unit))
    defined = {plain(one.name) for one in compiled}
    return Names(frozenset(name for name, one in own.items() if one.kind == "inline" and name not in defined),
                 frozenset(plain(name) for one in compiled for _, name in one.calls),
                 frozenset(own) | {name for name, one in common.items() if order.get(one.unit, 0) <= order.get(there, len(order))})


def fitting(unit: str, distance: int, calls: frozenset[str]) -> list[tuple[float, str, str]]:
    """(weight, function, why) for a call that 2002 has so far behind the one in front, in a function that has these calls."""
    here, found, seen = names(unit), [], {name: times for name, times, _ in by_distance().get(distance, [])}
    for name in (here.ours | here.lost) & here.earlier - SPECIAL.keys():
        alike, all_ = families()[family(name), distance], families()[family(name), -1]
        if name in here.lost and not all_:                          # nobody calls it: only its arguments speak
            if "std@@" not in name and not name.startswith("??") and distance >= 5 + 2 * arguments(name):
                found.append((3.0, name, "nobody calls it now"))
            continue
        if not alike:
            continue
        weight = 4 * (name in here.lost) + (name in calls) + 2 * alike / (all_ + 2) + min(alike, 50) / 50 + 0.5 * (name in seen)
        weight -= ("std@@" in name) + name.startswith(("??1", "??_"))       # an end of a life has no text, and the library is everywhere
        found.append((weight, name, f"{alike} of {all_} at {distance:#x}"))
    return sorted(found, reverse=True)


@cache
def arguments(name: str) -> int:
    """The parameters of a function and its object: each is pushed or loaded, in two bytes or more."""
    text = next(iter(brief.undecorated([name]).values()))
    inside = text[text.find("(") + 1:text.rfind(")")]
    depth, count = 0, 0 if inside in ("", "void") else 1
    for one in inside:
        depth += (one in "<(") - (one in ">)")
        count += one == "," and not depth
    return count + bool(re.match(r"\?\w+@.*@@[A-RT-X][AEB]", name) and "@@Y" not in name)
