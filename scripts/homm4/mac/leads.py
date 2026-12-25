"""homm4.mac.leads - calls that stand in the Mac program and that our source does not make.

    config/retail/mac-pairs.tsv --\\
    program, ours, tree -----------+--> build/mac/leads.tsv    a call there that no helper of ours reaches
    symbols/shapes.tsv ------------|--> build/mac/groups.tsv   the same calls behind one another in several functions
    mac/us-2.2.tsv ----------------|
    reviews/mac.tsv --------------/

Suggestions, no findings: homm4.mac says why.
"""
from __future__ import annotations

import pickle
import re
from collections import Counter, defaultdict
from collections.abc import Iterable, Sequence
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.core import tables, tsv
from homm4.core.project import ROOT
from homm4.mac import ours, pairs, tree, version
from homm4.sema import brief, shape

LEADS, GROUPS = ROOT / "build/mac/leads.tsv", ROOT / "build/mac/groups.tsv"
REVIEWS = ROOT / "config/reviews/mac.tsv"
COMPARED = ROOT / "build/mac/2002.pickle"
SUGGESTED, UNTOLD, VERSION, TAKEN, REFUSED = STATES = ("suggested", "cannot be told", "version may differ", "taken", "refused")
NEW = "not in 2002"
#: Numbers in a file have the byte order of the PC. The Mac turns each of them around, so it cannot take a whole array or structure.
ONE_VALUE = re.compile(r"\?(get|put)@@YA|\?\?[56]@YA")
MANY_VALUES = re.compile(r"\?(read|write)@@YAHAAV\?\$basic_streambuf")


def titles(names: Iterable[str]) -> dict[str, str]:
    """Names to read. VC6 leaves the arguments of a function template out of its name, so some differ only in their result."""
    text = brief.spelled(sorted(names))
    many = Counter(text.values())
    alike = [name for name, title in text.items() if many[title] > 1]
    return text | {name: brief.short(full).replace("__cdecl ", "") for name, full in pairs.undecorated(alike).items()}


class Place(NamedTuple):
    """A stretch of our function that 2002 has otherwise."""
    start: int
    end: int
    here: int           # calls in it
    there: int
    more: int           # bytes there


class Beside(NamedTuple):
    """A function of ours beside the debug build of 2002."""
    verdict: str
    places: tuple[Place, ...] = ()

    @property
    def equal(self) -> bool:
        return self.verdict in (shape.EQUAL, shape.UNUSED)

    def between(self, start: int, end: int) -> str | None:
        """What 2002 says of a part of our function, which begins and ends at a call; None: it has the same there."""
        if self.verdict == shape.NEW:
            return NEW
        if not (some := [place for place in self.places if place.start < end and place.end > start]):
            return None
        return (f"ours has {sum(place.here for place in some)} calls there, 2002 {sum(place.there for place in some)}, "
                f"{sum(place.more for place in some):+d} bytes")


def _compare(unit: str) -> tuple[dict[str, Beside], list[tables.Shape]]:
    found, lost = {}, []
    for row in shape.rows(unit):
        if row.ours is None:
            lost.append(row.debug)
        else:
            found[row.name] = Beside(row.verdict, tuple(Place(one.start, one.end, len(one.here), len(one.there), one.more)
                                                        for one in shape.apart(row)) if row.debug else ())
    return found, lost


@cache
def compared() -> tuple[dict[str, Beside], list[tables.Shape]]:
    """Every function of ours beside 2002, and the functions of 2002 that we lack."""
    source = ours.source()
    stamp = [path.stat().st_mtime_ns for path in (ours.CACHE, tables.SYMBOLS / "shapes.tsv", Path(__file__))]
    if COMPARED.is_file():
        with COMPARED.open("rb") as file:
            if pickle.load(file) == stamp:
                return pickle.load(file)
    found, lost = {}, {}
    with ProcessPoolExecutor(6) as pool:
        for some, gone in pool.map(_compare, source.order, chunksize=8):
            for name, new in some.items():
                if name not in found or shape.VERDICTS.index(new.verdict) < shape.VERDICTS.index(found[name].verdict):
                    found[name] = new
            lost.update((one.name, one) for one in gone if one.kind != "init")
    with COMPARED.open("wb") as file:
        pickle.dump(stamp, file)
        pickle.dump((found, list(lost.values())), file)
    return found, list(lost.values())


def made_by_compiler(name: str) -> bool:
    """Destructors, and copies of a whole object: a compiler writes them where a class has none."""
    return name.startswith(("??_", "??1", "??4")) or name.startswith("??0") and name.endswith(("ABV0@@Z", "ABU0@@Z"))


def _scope(name: str) -> str:
    """The class of a decorated name, without the arguments of a template."""
    found = re.match(r"\?{1,2}\$?\w+@(?:\?\$)?(\w*)", name)
    return found[1] if found else name


class Reach:
    """What a function of ours reaches, itself or through any chain of helpers that a compiler can copy."""

    def __init__(self, name: str) -> None:
        self.items = tree.items(name)
        self.inside = {item.name for item in self.items if item.name}
        for template in [name for name in self.inside if tree.library(name) and name in ours.source().functions]:
            self.inside |= tree.reached(template)           # a template calls the operators of what it holds
        if len(self.items) >= tree.LONG:
            self.inside |= tree.reached(name)


class Lead(NamedTuple):
    start: int          # the Mac function, and ours
    name: str
    helper: int         # the function that is called there, and ours if it has a pair
    known: str | None
    times: int
    same: bool          # the other calls and the texts agree
    alike: float | None # with the US program of 2.2
    then: str           # what 2002 has at that place
    state: str
    reason: tuple[str, ...]     # a text, and functions of ours that it speaks of


class Leads:
    def __init__(self) -> None:
        self.table = pairs.table()
        self.pairing = pairs.Pairing()
        for start, (name, how) in self.table.items():
            self.pairing.pair(start, name, how)
        self.pairing.tokens = {}
        self.there = self.pairing.there
        self.beside, self.lost = compared()
        self.address = pairs.addresses()
        self.version = version.likeness()
        self.callers: dict[int, set[int]] = defaultdict(set)
        for start, function in self.there.functions.items():
            for event in function.events:
                if event.kind == "call":
                    self.callers[event.what].add(start)
        self.reviews = {(row["function"], row["helper"]): row for row in tsv.read(REVIEWS)} if REVIEWS.is_file() else {}
        self.count: Counter[str] = Counter()

    def same(self, start: int, name: str, reach: Reach, without: int) -> bool:
        """Whether both functions agree in all but one call: the other calls of known functions, those that no compiler can copy, and
        the texts."""
        known, here = self.pairing.known, ours.source().functions[name]
        there = self.there.functions[start]
        calls = {known.get(event.what) for event in there.events if event.kind == "call" and event.what != without}
        texts = {event.what for event in there.events if event.kind == "text"}
        firm = {event.what for event in here.events if event.kind == "call" and event.what in self.pairing.taken
                and not tree.expands(event.what, here.unit) and not tree.library(event.what)}
        return (all(call in reach.inside for call in calls if call and not tree.library(call) and not made_by_compiler(call))
                and firm <= calls
                and {event.what for event in here.events if event.kind == "text"} <= texts
                and {f"text {text}" for text in texts} <= self.pairing.closure(name))

    @staticmethod
    def many_values(name: str, reach: Reach) -> bool:
        """Whether ours reads or writes bytes itself, not in the helpers for one value or for a string."""
        functions = ours.source().functions
        return any(MANY_VALUES.match(event.what) for one in {name, *reach.inside} & functions.keys()
                   if not ONE_VALUE.match(one) and "string16" not in one
                   for event in functions[one].events if event.kind == "call")

    def through(self, name: str, wanted: Sequence[str]) -> str | None:
        """A function of another unit that ours calls and that makes the call: perhaps an inline one, which the Mac's compiler copied."""
        functions = ours.source().functions
        for called in dict.fromkeys(item.name for item in tree.items(name) if item.name in functions):
            if not tree.library(called) and not tree.expands(called, functions[name].unit) \
                    and any(item.name in wanted for item in tree.items(called)):
                return called
        return None

    def library(self, votes: dict[int, Counter[str]]) -> set[int]:
        """Functions there without a pair that most often stand where ours has one of the library."""
        return {start for start, count in votes.items() if sum(number for name, number in count.items() if tree.library(name)
                                                               or made_by_compiler(name)) > 0.5 * sum(count.values())}

    def then(self, start: int, name: str, helper: int) -> str | None:
        """What 2002 has where the Mac calls a function; None if it has what ours has.

            there    a    X    b            a and b are the nearest calls that both have
            ours     a  .......b            2002 has nothing copied: a call that ours lacks makes that stretch another one
        """
        pairing, here = self.pairing, tree.items(name)
        keys, unknown = pairing.keys(start)
        placed = tree.laid(keys, here, {key: pairing.weigh(key) for key in keys if key})
        function = ours.source().functions[name]
        at = [event.at for event in function.events if event.kind in ("call", "virtual")]
        outer, order = [], -1                               # for each item, which of our own calls it lies in
        for item in here:
            order += item.depth == 0
            outer.append(order)
        own = [item for item in here if item.depth == 0]
        said = []
        for index, key in enumerate(keys):
            if unknown[index] != helper and (key is None or pairing.taken.get(key[5:]) != helper):
                continue
            before = max((outer[i] for column, i in placed if column < index), default=-1)
            behind = min((outer[i] for column, i in placed if column > index), default=len(own))
            if before == behind:                            # in a helper of ours that was copied there
                inner = self.beside.get(own[before].name or "")
                said.append(None if inner is None or inner.equal else f"in {own[before].name}")
                continue
            first, last = at[before] if before >= 0 else 0, at[behind] if behind < len(own) else function.size
            text = self.beside[name].between(first, last)
            if text is None and any(item.name and tree.expands(item.name, function.unit) and (inner := self.beside.get(item.name))
                                    and not inner.equal for item in own[before + 1:behind]):
                text = "the same there, but a helper that ours calls there differs"
            said.append(text)
        return next((text for text in said if text), None)

    def rows(self) -> list[Lead]:
        found, votes = [], self.pairing.learn()
        library = self.library(votes)
        likely = {helper: [name for name, number in count.most_common(3) if number > 0.2 * sum(count.values())] for helper, count in votes.items()}
        for start, name in sorted(self.pairing.known.items()):
            if tree.library(name) or made_by_compiler(name) or (beside := self.beside.get(name)) is None:
                continue
            self.count["pairs read"] += 1
            if beside.equal:
                self.count["of them have the size and the calls of 2002: nothing is missing"] += 1
                continue
            called = Counter(event.what for event in self.there.functions[start].events if event.kind == "call")
            reach, offered = Reach(name), defaultdict(set)
            for asked, some in self.pairing.gaps(start, name):
                for one in asked:
                    offered[one].update(helper for helper, _ in some if not tree.library(helper) and not made_by_compiler(helper))
            for helper, times in called.items():
                known = self.pairing.known.get(helper)
                if (helper == start or helper in library or self.pairing.runtime(helper)
                        or known and (tree.library(known) or made_by_compiler(known))):
                    self.count["calls of a library or of what a compiler makes itself"] += 1
                    continue
                if known in reach.inside or known == name:
                    self.count["calls that ours makes, too, in a helper or itself"] += 1
                    continue
                if (then := self.then(start, name, helper)) is None:
                    self.count["calls that 2002 has not either: its code is ours there"] += 1
                    continue
                if not known and any(one in offered[helper] for one in likely.get(helper, ())):
                    self.count["calls for which ours has what stands for that function elsewhere, too, though it has no pair"] += 1
                    continue
                same = self.same(start, name, reach, helper)
                alike = self.version.get(self.address.get(name, -1))
                state, reason = SUGGESTED, ()
                if review := self.reviews.get((name, known or f"{helper:#x}")):
                    state, reason = review["state"], (review["note"],)
                elif self.there.system(start, 0) or self.there.system(helper):
                    state, reason = UNTOLD, ("the Mac has code of its own there: it calls the system",)
                elif any(ONE_VALUE.match(one) for one in ([known] if known else likely.get(helper, ()))) \
                        and self.many_values(name, reach):
                    state, reason = UNTOLD, ("byte order: the Mac reads and writes value by value what Windows takes at once",)
                elif known and (some := sorted(one for one in reach.inside if one in ours.source().functions and one != known
                                               and pairs.method(one) == pairs.method(known) and _scope(one) == _scope(known))):
                    reason = ("ours calls another overload or instance of it: a hint at a type", *some[:3])
                    if ONE_VALUE.match(known):
                        state, reason = UNTOLD, ("the Mac has one `get` and `put` for types of the same size; ours", *some[:3])
                elif outer := self.through(name, [known] if known else likely.get(helper, ())):
                    reason = ("ours reaches it only through a function of another unit; an inline one?", outer)
                elif not known and (some := self.plausible(helper, offered[helper])):
                    state, reason = UNTOLD, ("ours has calls there without a pair", *some)
                elif alike is not None and alike < 1 or alike is None and not same:
                    state, reason = VERSION, ("the code changed since 2.2" if alike is not None else "other calls or texts differ, too",)
                elif not known and likely.get(helper):
                    reason = ("elsewhere it stands for", *likely[helper])
                found.append(Lead(start, name, helper, known, times, same, alike, then, state, reason))
        places = Counter(lead.helper for lead in found if lead.state == SUGGESTED)

        def order(lead: Lead) -> tuple:
            return (STATES.index(lead.state), not self.supports(lead.then), lead.known is not None, -places[lead.helper],
                    -len(self.callers[lead.helper]), lead.helper, lead.then != NEW, not lead.same, lead.name)

        return sorted(found, key=order)

    @staticmethod
    def supports(then: str) -> bool:
        """Whether 2002 allows a call more at that place."""
        counts = re.match(r"ours has (\d+) calls there, 2002 (\d+)", then)
        return counts is None or int(counts[2]) > int(counts[1])

    def plausible(self, helper: int, names: set[str]) -> list[str]:
        """Which of these the function there can be, by its size and content; the best three."""
        size, functions = self.there.functions[helper].size, ours.source().functions
        some = [(self.pairing.alike(helper, name), name) for name in names if 0.25 < size / functions[name].size < 4]
        return [name for value, name in sorted(some, reverse=True)[:3] if value > -2]

    def fitting(self, helper: int) -> list[str]:
        """Inline functions of 2002 that we lack, with about this size and number of calls."""
        function = self.there.functions[helper]
        calls = sum(event.kind in ("call", "virtual", "import") for event in function.events)
        some = [(abs(one.sizes[-1] - 1.1 * function.size), one.name) for one in self.lost if one.kind == "inline"
                and 0.5 * function.size <= one.sizes[-1] <= 2 * function.size and calls <= len(one.calls) <= calls + 4]
        return [name for _, name in sorted(some)[:3]]

    def groups(self) -> list[tuple[tuple[str, ...], list[str]]]:
        """Calls behind one another that several functions have there, and that ours writes out in each of them. 2002 copied nothing: a
        function that it has counts only if it has fewer calls than ours in a stretch that holds the group."""
        found: dict[tuple[str, ...], set[str]] = defaultdict(set)
        for start, name in self.pairing.known.items():
            if tree.library(name) or made_by_compiler(name) or (beside := self.beside.get(name)) is None or beside.equal:
                continue
            keys, _ = self.pairing.keys(start)
            here = tree.items(name)
            placed = dict(tree.laid(keys, here, {key: self.pairing.weigh(key) for key in keys if key}))
            function = ours.source().functions[name]
            at = [event.at for event in function.events if event.kind in ("call", "virtual")]
            own = {index: order for order, index in enumerate(index for index, item in enumerate(here) if item.depth == 0)}
            run: list[tuple[str, int]] = []
            for index in range(len(keys) + 1):
                key = keys[index] if index < len(keys) else None
                if key and key.startswith("call ") and not tree.library(key[5:]) and not made_by_compiler(key[5:]) \
                        and placed.get(index) in own:
                    run.append((key[5:], at[own[placed[index]]]))
                    continue
                for first in range(len(run)):
                    for last in range(first + 1, min(len(run), first + 6)):
                        if beside.verdict == shape.NEW or any(place.start < run[first][1] and place.end >= run[last][1]
                                                              and place.there < place.here for place in beside.places):
                            found[tuple(one for one, _ in run[first:last + 1])].add(name)
                run = []
        # `new t(...)` is several calls in every source
        rows = [(group, sorted(names)) for group, names in found.items() if len(names) > 1
                and len({one for one in group if not one.startswith(("??2", "??0"))}) > 1]
        whole = {(group[a:b], tuple(names)) for group, names in rows for a in range(len(group)) for b in range(a + 2, len(group) + 1)
                 if b - a < len(group)}
        return sorted((row for row in rows if (row[0], tuple(row[1])) not in whole), key=lambda row: (-len(row[1]), -len(row[0]), row[0]))


def write() -> None:
    leads = Leads()
    rows, groups = leads.rows(), leads.groups()
    fits = {helper: leads.fitting(helper) for helper in {lead.helper for lead in rows if not lead.known}}
    names = {name for lead in rows for name in (lead.name, lead.known, *lead.reason[1:], *fits.get(lead.helper, ())) if name}
    names |= {one for group, some in groups for one in (*group, *some)} | {lead.then[3:] for lead in rows if lead.then.startswith("in ")}
    text = titles(names)
    source, functions = ours.source().functions, leads.there.functions

    def said(names: Sequence[str]) -> str:
        return "; ".join(text.get(name, name) for name in names)

    tsv.write(LEADS, ["state", "helper", "size", "callers", "name", "fits", "unit", "function", "address", "mac", "times", "2002", "same",
                      "us-2.2", "reason"],
              ((lead.state, f"{lead.helper:#x}", functions[lead.helper].size, len(leads.callers[lead.helper]),
                said([lead.known]) if lead.known else "-", said(fits.get(lead.helper, ())) or "-",
                source[lead.name].unit, said([lead.name]), hex(leads.address[lead.name] + 0x400000) if lead.name in leads.address else "-",
                f"{lead.start:#x}", lead.times, f"in {said([lead.then[3:]])}" if lead.then.startswith("in ") else lead.then,
                "yes" if lead.same else "no", "-" if lead.alike is None else f"{lead.alike:.3f}",
                ": ".join(filter(None, (*lead.reason[:1], said(lead.reason[1:])))) or "-") for lead in rows),
              "Calls of the Mac program that our source does not make: `homm4 mac leads`. Suggestions; `homm4 mac --help` says how to read them.")
    tsv.write(GROUPS, ["functions", "calls", "group", "where"],
              ((len(some), len(group), " | ".join(text.get(name, name) for name in group), said(some[:8])) for group, some in groups),
              "The same calls behind one another in several functions of the Mac program, written out in each of ours: perhaps a helper that\n"
              "both compilers copied. `homm4 mac leads` writes it; `homm4 mac --help` says how to read it.")
    states = Counter(lead.state for lead in rows)
    for what, number in leads.count.items():
        print(f"[mac] {number:,} {what}")
    print("[mac] " + ", ".join(f"{states[state]:,} {state}" for state in STATES if states[state]) + f" --> {LEADS.relative_to(ROOT)}")
    print(f"[mac] {len(groups):,} groups of calls --> {GROUPS.relative_to(ROOT)}")


def run(units: list[str], top: int) -> int:
    write()
    rows = [row for row in tsv.read(LEADS) if not units or row["unit"] in units]
    for row in rows[:top]:
        print(f"\n{row['state']}: {row['name'] if row['name'] != '-' else row['helper']}  ({row['size']} bytes, {row['callers']} callers)"
              + (f"\n    may be {row['fits']}" if row["fits"] != "-" else "") + f"\n    in {row['unit']}: {row['function']}  {row['address']}"
              f"\n    2002: {row['2002']}; the rest agrees: {row['same']}; US 2.2: {row['us-2.2']}"
              + (f"; {row['reason']}" if row["reason"] != "-" else ""))
    if len(rows) > top:
        print(f"\n[mac] {len(rows) - top:,} more in {LEADS.relative_to(ROOT)}")
    return 0
