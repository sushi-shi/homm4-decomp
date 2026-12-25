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
from collections import Counter, defaultdict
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


class Beside(NamedTuple):
    """A function of ours beside the debug build of 2002."""
    verdict: str
    more: int           # bytes there
    calls: int          # more calls there

    @property
    def equal(self) -> bool:
        return self.verdict in (shape.EQUAL, shape.UNUSED)

    def text(self) -> str:
        if self.verdict == shape.NEW:
            return NEW
        return "equal" if self.equal else f"{self.calls:+d} calls, {self.more:+d} bytes"


def _compare(unit: str) -> tuple[dict[str, Beside], list[tables.Shape]]:
    found, lost = {}, []
    for row in shape.rows(unit):
        if row.ours is None:
            lost.append(row.debug)
        elif row.debug is None:
            found[row.name] = Beside(row.verdict, 0, 0)
        else:
            found[row.name] = Beside(row.verdict, row.debug.sizes[-1] - row.ours.size, len(row.debug.calls) - len(row.ours.calls))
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


class Reach:
    """What a function of ours reaches, itself or through any chain of helpers that a compiler can copy."""

    def __init__(self, name: str) -> None:
        self.items = tree.items(name)
        self.inside = {item.name for item in self.items if item.name}
        for library in [name for name in self.inside if tree.LIBRARY.search(name) and name in ours.source().functions]:
            self.inside |= tree.reached(library)            # a template calls the operators of what it holds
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
    state: str
    reason: str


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
                and not tree.expands(event.what, here.unit) and not tree.LIBRARY.search(event.what)}
        return (all(call in reach.inside for call in calls if call and not tree.LIBRARY.search(call) and not made_by_compiler(call))
                and firm <= calls
                and {event.what for event in here.events if event.kind == "text"} <= texts
                and {f"text {text}" for text in texts} <= self.pairing.closure(name))

    def library(self) -> set[int]:
        """Functions there without a pair that most often stand where ours has one of the library."""
        found = set()
        for start, count in self.pairing.learn().items():
            total = sum(count.values())
            if sum(number for name, number in count.items() if tree.LIBRARY.search(name) or made_by_compiler(name)) > 0.5 * total:
                found.add(start)
        return found

    def rows(self) -> list[Lead]:
        found, library = [], self.library()
        for start, name in sorted(self.pairing.known.items()):
            if tree.LIBRARY.search(name) or (beside := self.beside.get(name)) is None:
                continue
            self.count["pairs read"] += 1
            if beside.equal:
                self.count["pairs whose calls 2002 has as ours"] += 1
                continue
            called = Counter(event.what for event in self.there.functions[start].events if event.kind == "call")
            reach, offered = Reach(name), {}
            for asked, some in self.pairing.gaps(start, name):
                for one in asked:
                    offered.setdefault(one, set()).update(helper for helper, _ in some if not tree.LIBRARY.search(helper)
                                                          and not made_by_compiler(helper))
            for helper, times in called.items():
                known = self.pairing.known.get(helper)
                if helper == start or helper in library or known and (tree.LIBRARY.search(known) or made_by_compiler(known)):
                    self.count["calls of the library or made by a compiler"] += 1
                    continue
                if known in reach.inside or known == name:
                    self.count["calls that ours reaches"] += 1
                    continue
                same = self.same(start, name, reach, helper)
                alike = self.version.get(self.address.get(name, -1))
                state, reason = SUGGESTED, ""
                if review := self.reviews.get((name, known or f"{helper:#x}")):
                    state, reason = review["state"], review["note"]
                elif not known and offered.get(helper):
                    some = sorted(offered[helper], key=lambda one: -self.pairing.alike(helper, one))
                    state, reason = UNTOLD, f"ours calls {len(some)} there that have no pair: " + ", ".join(some[:3])
                elif alike is not None and alike < 1 or alike is None and not same:
                    state, reason = VERSION, "the code changed since 2.2" if alike is not None else "other calls or texts differ, too"
                found.append(Lead(start, name, helper, known, times, same, alike, state, reason))
        places = Counter(lead.helper for lead in found if lead.state == SUGGESTED)

        def order(lead: Lead) -> tuple:
            return (STATES.index(lead.state), lead.known is not None, -places[lead.helper], -len(self.callers[lead.helper]), lead.helper,
                    self.beside[lead.name].text() != NEW, not lead.same, lead.name)

        return sorted(found, key=order)

    def fitting(self, helper: int) -> list[str]:
        """Inline functions of 2002 that we lack, with about this size and number of calls."""
        function = self.there.functions[helper]
        calls = sum(event.kind in ("call", "virtual", "import") for event in function.events)
        some = [(abs(one.sizes[-1] - 1.1 * function.size), one.name) for one in self.lost if one.kind == "inline"
                and 0.5 * function.size <= one.sizes[-1] <= 2 * function.size and calls <= len(one.calls) <= calls + 4]
        return [name for _, name in sorted(some)[:3]]

    def groups(self) -> list[tuple[tuple[str, ...], list[str]]]:
        """Calls behind one another that several functions have there, and that ours writes out in each of them."""
        found: dict[tuple[str, ...], set[str]] = defaultdict(set)
        for start, name in self.pairing.known.items():
            if tree.LIBRARY.search(name) or (beside := self.beside.get(name)) is None or beside.equal:
                continue
            keys, _ = self.pairing.keys(start)
            here = tree.items(name)
            weights = {key: self.pairing.weigh(key) for key in keys if key}
            placed = dict(tree.laid(keys, here, weights))
            run: list[str] = []
            for index in range(len(keys) + 1):
                key = keys[index] if index < len(keys) else None
                own = key and key.startswith("call ") and not tree.LIBRARY.search(key[5:]) and not made_by_compiler(key[5:])
                if own and index in placed and here[placed[index]].depth == 0:
                    run.append(key[5:])
                    continue
                for first in range(len(run)):
                    for last in range(first + 2, min(len(run), first + 6) + 1):
                        found[tuple(run[first:last])].add(name)
                run = []
        rows = [(group, sorted(names)) for group, names in found.items() if len(names) > 1 and len(set(group)) > 1]
        whole = {(group[a:b], tuple(names)) for group, names in rows for a in range(len(group)) for b in range(a + 2, len(group) + 1)
                 if b - a < len(group)}
        return sorted((row for row in rows if (row[0], tuple(row[1])) not in whole), key=lambda row: (-len(row[1]), -len(row[0]), row[0]))


def write() -> None:
    leads = Leads()
    rows, groups = leads.rows(), leads.groups()
    names = {lead.name for lead in rows} | {lead.known for lead in rows if lead.known} | {one for group, some in groups for one in (*group, *some)}
    fits = {helper: leads.fitting(helper) for helper in {lead.helper for lead in rows if not lead.known}}
    names |= {name for some in fits.values() for name in some}
    names |= {name for lead in rows if lead.state == UNTOLD for name in lead.reason.split(": ", 1)[1].split(", ") if name}
    text = brief.spelled(sorted(names))
    units, functions = ours.source().functions, leads.there.functions

    def told(lead: Lead) -> str:
        return ": ".join([lead.reason.split(": ", 1)[0], "; ".join(text.get(name, name) for name in lead.reason.split(": ", 1)[1].split(", "))]
                         ) if lead.state == UNTOLD else lead.reason

    tsv.write(LEADS, ["state", "helper", "size", "callers", "name", "fits", "unit", "function", "address", "mac", "times", "2002", "same",
                      "us-2.2", "reason"],
              ((lead.state, f"{lead.helper:#x}", functions[lead.helper].size, len(leads.callers[lead.helper]),
                text.get(lead.known, lead.known) if lead.known else "-", "; ".join(text.get(name, name) for name in fits.get(lead.helper, ())) or "-",
                units[lead.name].unit, text.get(lead.name, lead.name), hex(leads.address[lead.name] + 0x400000) if lead.name in leads.address else "-",
                f"{lead.start:#x}", lead.times, leads.beside[lead.name].text(), "yes" if lead.same else "no",
                "-" if lead.alike is None else f"{lead.alike:.3f}", told(lead) or "-") for lead in rows),
              "Calls of the Mac program that our source does not make: `homm4 mac leads`. Suggestions; `homm4 mac --help` says how to read them.")
    tsv.write(GROUPS, ["functions", "calls", "group", "where", "2002"],
              ((len(some), len(group), " | ".join(text.get(name, name) for name in group), "; ".join(text.get(name, name) for name in some[:8]),
                "; ".join(dict.fromkeys(leads.beside[name].text() for name in some))) for group, some in groups),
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
