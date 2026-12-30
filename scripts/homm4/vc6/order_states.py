"""homm4 order --states - declarations that put the type information and the adjustors of a unit into the order of the original.

    homm4 order --states [UNIT...]         all units whose order the original shows, or these, with all that was tried
    ... --image FOLDER                     where the original has each thing: from this image of `homm4 link` (build/link)
    ... --seconds N  --tries N             for each kind of search in one unit, and compiles of what it finds (60, 8)
    ... --again                            search also where the last run has an answer

The order of these things in an object follows the addresses of the classes in the compiler's memory (homm4.vc6.memory), and everything
that is read in front of a class moves it. So a unit whose text is right has them in a chance order, until the state of the memory is that
of the original, too. A state here is a few plain declarations in the unit's own source that nobody uses:

    class t_adventure_object;              a class of the game named once more, between two #includes
    #define q_1_name                       a plain name, once or several times; the table writes @ for the number

  1. records what the compiler takes of its memory for each unit whose text has changed: a few seconds for each
  2. reads from the image what the original says of the order (homm4.vc6.class_order)
  3. calculates which declarations fulfil all of it at once
  4. compiles them, one after the other, until the object itself has everything: the order of type information and adjustors, the marks, the
     checksums, the same code in every function, and no two functions in a new order

A state proves only that a small change is enough. It is no finding about the source: many others would do, and what is written into the
source in the end is a choice, once everything else is settled (docs/matching/README.md, "A state of the compiler").

    build/vc6/memory/<unit>/  build/order/places.tsv --> build/order/states.tsv     one row for each unit; the source is never changed
"""
from __future__ import annotations

import argparse
import hashlib
import random
import re
import time
from collections import Counter
from collections.abc import Iterable, Iterator
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field
from functools import cache
from itertools import repeat, zip_longest
from pathlib import Path
from typing import NamedTuple, TypeVar

from homm4.build.link import FOLDER
from homm4.compile import cc
from homm4.core import coff, tables, tsv, wine
from homm4.core.project import ROOT, sources
from homm4.vc6 import class_order, memory
from homm4.vc6.class_order import ADJUSTORS, CHECKSUM, CODE, MARK, OTHER, OUT, TYPE, Fault
from homm4.vc6.memory import HEAP, Heap, Requests, request

JOBS = 6                                # compiles at a time
DRAWS = 100                             # random states that say how many would do
TABLE = OUT / "states.tsv"
WRONG = (TYPE, ADJUSTORS, MARK, CHECKSUM)
HEADER = "precompiled"

#: What a declaration of a name that nobody uses takes, measured with the watched compiler; @ is a number. One text for each kind: a
#: function takes what `extern` takes, a constant what a typedef takes. The names have 8, 12, 16 and 20 bytes in the memory.
PLAIN = {text: tuple(request(*one) for one in wanted) for text, wanted in {
    "#define q_@_n": ((4, 16), (HEAP, 8), (3, 8), (HEAP, 16)),
    "#define q_@_name": ((4, 16), (HEAP, 12), (3, 8), (HEAP, 16)),
    "#define q_@_longname": ((4, 16), (HEAP, 16), (3, 8), (HEAP, 16)),
    "#define q_@_a_longer_name": ((4, 16), (HEAP, 20), (3, 8), (HEAP, 16)),
    "extern int q_@_name;": ((4, 16), (HEAP, 12), (HEAP, 60)),
    "typedef int q_@_name;": ((4, 16), (HEAP, 12), (HEAP, 60), (HEAP, 8)),
}.items()}
#: These also change the order of requests behind them, which nobody has worked out. So few of the states with them stand the test.
SCOPED = {text: tuple(request(*one) for one in wanted) for text, wanted in {
    "class q_@_class;": ((4, 16), (HEAP, 12), (HEAP, 48), (9, 20), (HEAP, 72)),
    "class q_@_another_class;": ((4, 16), (HEAP, 20), (HEAP, 48), (9, 20), (HEAP, 72)),
    "enum q_@_enum { q_@_value };": ((4, 16), (HEAP, 12), (HEAP, 48), (5, 12), (4, 16), (HEAP, 12), (HEAP, 48), (9, 20), (HEAP, 40), (HEAP, 72)),
    "template <class t_type> class q_@_name;": ((4, 16), (HEAP, 12), (HEAP, 48), (9, 20), (HEAP, 72), (5, 12), (HEAP, 60), (HEAP, 12), (HEAP, 8)),
}.items()}


# ---------------------------------------------------------------- a state
class Declaration(NamedTuple):
    """`times` declarations in front of a line of the unit's own source."""
    line: int
    times: int
    text: str

    def __str__(self) -> str:
        return f"{self.line}: {f'{self.times} x ' if self.times > 1 else ''}{self.text}"

    @classmethod
    def parse(cls, text: str) -> Declaration:
        line, times, text = re.fullmatch(r"(\d+): (?:(\d+) x )?(.+)", text).groups()
        return cls(int(line), int(times or 1), text)

    @property
    def forward(self) -> str | None:
        """The class of the game that it names once more."""
        found = re.fullmatch(r"(?:class|struct) (\w+);", self.text)
        return found[1] if found else None


State = tuple[Declaration, ...]
Result = TypeVar("Result")


def spelled(state: State) -> str:
    return " | ".join(map(str, state))


def parsed(text: str) -> State:
    return tuple(map(Declaration.parse, text.split(" | "))) if text else ()


def with_state(unit: str, state: State) -> str:
    """The source of the unit with the declarations in it."""
    lines, number = sources()[unit].path.read_text("latin-1").splitlines(keepends=True), 0
    added: dict[int, list[str]] = {}
    for one in state:
        for _ in range(one.times):
            number += 1
            added.setdefault(one.line, []).append(one.text.replace("@", str(number)) + "\n")
    return "".join("".join(added.get(at, ())) + line for at, line in enumerate(lines, 1))


# ---------------------------------------------------------------- where a declaration can stand
def bare(text: str) -> list[str]:
    """The lines without comments and strings."""
    text = re.sub(r"/\*.*?\*/", lambda match: "\n" * match[0].count("\n"), text, flags=re.S)
    return [re.sub(r'"(?:\\.|[^"\\])*"', '""', line).split("//")[0].rstrip() for line in text.split("\n")]


def openings(unit: str) -> tuple[list[int], list[int]]:
    """The lines of a source in front of which a declaration can stand: its #includes behind the first one, and behind the #includes each line
    at the margin that begins something. Not inside of an #if."""
    lines, depth, includes, others, last = bare(sources()[unit].path.read_text("latin-1")), 0, [], [], ""
    for number, line in enumerate(lines, 1):
        directive = re.match(r"\s*#\s*(\w+)", line)
        if directive and directive[1] == "include" and not depth:
            includes.append(number)
        elif not depth and line[:1] not in ("", "{", "}", "#", "\t", " ", ")", ":") and last[-1:] in ("}", ";"):
            others.append(number)
        if directive:
            depth += (directive[1] in ("if", "ifdef", "ifndef")) - (directive[1] == "endif")
        last = line or last
    return includes[1:], [number for number in others if number > max(includes, default=0)]


@cache
def struct_names() -> frozenset[str]:
    """The classes that our headers declare with `struct`."""
    return frozenset(name for folder in wine.GAME_FOLDERS for path in folder.glob("*.h")
                     for name in re.findall(r"^\s*struct\s+(\w+)", path.read_text("latin-1"), re.M))


class Unit:
    """A unit with what its state is calculated from."""

    def __init__(self, name: str):
        self.name, self.requests = name, memory.read(name)
        self.original = class_order.originals()[name]
        self.names = class_order.Names(self.requests, memory.read(HEADER) if uses_header(name) else None)
        self.pieces = class_order.pieces(coff.Coff.read(cc.BASE / f"{name}.obj"))
        self.demand = class_order.demand(name, self.original, self.pieces, self.requests, self.names)
        self.includes, others = openings(name)
        self.at = {line: self.requests.first[line] for line in (*self.includes, *others) if line in self.requests.first}
        self.own = set(re.findall(r"\b(?:class|struct)\s+(\w+)\s*(?:[:{]|$)", "\n".join(bare(sources()[name].path.read_text("latin-1"))), re.M))

    @property
    def lacks_class(self) -> bool:
        """In the original a class of the kind that has the mark lies below those that the unit writes, and it has none that could."""
        order = self.demand.order
        return bool(order.written) and not order.unwritten

    def forwards(self) -> Iterator[tuple[int, Declaration]]:
        """Each class that its name alone makes, named once more in front of an #include that is read before it."""
        for number, class_ in enumerate(self.requests.classes):
            # A class of the source itself mostly stands in its unnamed namespace; outside of it the name is another class.
            if not re.fullmatch(r"[A-Za-z_]\w*", class_.name) or class_.name in self.own or not self.requests.is_forward(number):
                continue
            word = "struct" if class_.name in struct_names() else "class"
            for line in self.includes:
                if line in self.at and self.at[line] < class_.request - 2:
                    yield number, Declaration(line, 1, f"{word} {class_.name};")

    def changed(self, state: State) -> Requests:
        """What the first pass takes with these declarations."""
        kinds, number = PLAIN | SCOPED, {class_.name: number for number, class_ in enumerate(self.requests.classes)}
        found = self.requests.earlier((number[one.forward], self.at[one.line]) for one in state if one.text not in kinds)
        # `earlier` has put the other declarations into the way: count them.
        forward = sorted(self.at[one.line] for one in state if one.text not in kinds)
        return found.more((self.at[one.line] + len(memory.FORWARD) * sum(at < self.at[one.line] for at in forward), kinds[one.text] * one.times)
                          for one in state if one.text in kinds)

    def fulfils(self, state: State) -> bool:
        return Heap(self.changed(state), self.demand.order).keys()[0]

    def is_possible(self, state: State) -> bool:
        """Whether it can be written into the source as it is now."""
        known = {class_.name for class_ in self.requests.classes}
        return all(one.line in self.at and (one.text in PLAIN or one.text in SCOPED or one.forward in known) for one in state)


def uses_header(unit: str) -> bool:
    return cc.header_of(cc.flags_of(unit), "/Yu") is not None


# ---------------------------------------------------------------- the search
def in_order(state: Iterable[Declaration]) -> State:
    """As `changed` counts them: from top to bottom, and in front of one line the plain names first."""
    return tuple(sorted(state, key=lambda one: (one.line, one.forward is not None)))


def plain(unit: Unit, seconds: float, most: int, kinds: dict[str, tuple[int, ...]]) -> list[State]:
    """States of plain names. heap.c looks for them."""
    lines = {at: line for line, at in sorted(unit.at.items(), reverse=True)}
    texts, places = list(kinds), sorted(lines)
    answers = Heap(unit.requests, unit.demand.order, places, [kinds[text] for text in texts]).search(seconds, most)
    found = dict.fromkeys(in_order(Declaration(lines[one.at], one.times, texts[one.kind]) for one in answer) for answer in answers)
    return sorted(found, key=lambda state: (len(state), sum(one.times for one in state)))


def forward(unit: Unit, seconds: float, most: int) -> list[State]:
    """States of one class of the game, or of a library, that is named once more."""
    every, found, end = [(one,) for _, one in unit.forwards()], [], time.monotonic() + seconds
    random.Random(5).shuffle(every)
    every.sort(key=lambda state: not state[0].forward.startswith("t_"))
    for state in every:
        if len(found) == most or time.monotonic() > end:
            break
        if unit.fulfils(state):
            found.append(state)
    return found


def mixed(unit: Unit, seconds: float, most: int) -> list[State]:
    """States of up to three classes and some plain names, by chance."""
    chance, end, found = random.Random(5), time.monotonic() + seconds, []
    every, lines, texts = [one for _, one in unit.forwards()], sorted(unit.at), list(PLAIN)
    while every and len(found) < most and time.monotonic() < end:
        classes = chance.sample(every, min(len(every), chance.choice((1, 1, 2, 2, 3))))
        if len({one.text for one in classes}) < len(classes):
            continue
        names = [Declaration(chance.choice(lines), chance.randrange(1, 9), chance.choice(texts)) for _ in range(chance.choice((0, 1, 1, 2)))]
        if unit.fulfils(state := in_order([*classes, *names])):
            found.append(state)
    return found


def states(unit: Unit, seconds: float) -> list[State]:
    """States that fulfil every condition by the calculation. The simplest kinds come first, in turn."""
    if unit.lacks_class or not unit.at:
        return []
    simple = forward(unit, seconds / 3, 6), plain(unit, seconds * 2 / 3, 10, PLAIN)
    if any(simple):
        return [state for pair in zip_longest(*simple) for state in pair if state]
    return mixed(unit, seconds, 6) or plain(unit, seconds, 10, PLAIN | SCOPED)


def share(unit: Unit) -> float:
    """How many of the states that a random change in front makes fulfil every condition."""
    chance, held = random.Random(5), 0
    for _ in range(DRAWS):
        places = [int(len(unit.requests.words) * chance.random() ** 2) for _ in range(chance.randrange(1, 4))]
        names = [(at, [word for _ in range(chance.randrange(1, 400)) for word in (request(4, 16), request(HEAP, 4 * chance.randrange(1, 9)))])
                 for at in places]
        held += Heap(unit.requests.more(names), unit.demand.order).keys()[0]
    return held / DRAWS


# ---------------------------------------------------------------- one unit
@dataclass
class Row:
    """A line of the table."""
    unit: str
    requests: int
    conditions: int
    wrong: Counter                      # what the object has in another order
    unexplained: int = 0                # neighbours in our own object that the calculation puts the other way round
    share: float | None = None
    needs: str = "right"                # `right`, `solved`, `header`: no class can have the mark, `open`
    state: State = ()
    made_from: str = ""
    holds: bool = True                  # whether the calculation says that every condition is fulfilled
    lost: int = 0
    broken: list[tuple[str, str, str]] = field(default_factory=list)
    found: list[State] = field(default_factory=list)                    # by the calculation, not tried yet
    tried: list[tuple[State, list[Fault]]] = field(default_factory=list)

    FIELDS = ("unit", "requests", "conditions", *WRONG, "unexplained", "share", "needs", "state", "made_from")

    def cells(self) -> list[object]:
        return [self.unit, self.requests, self.conditions, *(self.wrong[kind] or "-" for kind in WRONG), self.unexplained or "-",
                "-" if self.share is None else f"{self.share:.2f}", self.needs, spelled(self.state) or "-", self.made_from]

    @classmethod
    def read(cls, row: dict[str, str]) -> Row:
        wrong = Counter({kind: int(row[kind]) for kind in WRONG if row[kind] != "-"})
        return cls(row["unit"], int(row["requests"]), int(row["conditions"]), wrong,
                   0 if row["unexplained"] == "-" else int(row["unexplained"]), None if row["share"] == "-" else float(row["share"]),
                   row["needs"], parsed(row["state"].removeprefix("-")), row["made_from"])


def made_from(unit: str) -> str:
    """Of the unit's requests and of what the original says, in short: with the same of both the answer is the same."""
    texts = (memory.OUT / unit / "key", memory.OUT / HEADER / "key", OUT / "places.key", class_order.BLOCKS)
    return hashlib.sha256(b"".join(path.read_bytes() for path in texts)).hexdigest()[:16]


def analyse(name: str, seconds: float, before: State) -> Row:
    """What is wrong in the unit, and what the calculation finds for it. `before`: the state of the last run."""
    unit, faults = Unit(name), class_order.faults(cc.BASE / f"{name}.obj", class_order.originals()[name])
    order, reasons = unit.demand.order, unit.demand.reasons
    holds, keys = Heap(unit.requests, order).keys()

    def is_broken(condition: memory.Condition) -> bool:
        low, high = (keys[number] if number >= 0 else -1 - number for number in condition)
        return low >= high

    row = Row(name, len(unit.requests.words), len(order.conditions) + bool(order.written),
              Counter(fault.kind for fault in faults if fault.kind in WRONG), made_from=made_from(name), holds=holds, lost=unit.demand.lost,
              unexplained=sum(map(is_broken, class_order.law(unit.pieces, unit.names).order.conditions)),
              broken=[reason for condition, reason in zip(order.conditions, reasons) if is_broken(condition)])
    if row.conditions:
        row.share = share(unit)
    if not row.wrong:
        return row
    row.needs = "header" if unit.lacks_class else "open"
    if before and unit.is_possible(before) and unit.fulfils(before):
        row.found = [before]
    row.found += [state for state in states(unit, seconds) if state != before]
    return row


# ---------------------------------------------------------------- the object has the last word
def compiled(unit: str) -> list[Fault]:
    """What is wrong in the object of a unit with another text in place of its source, which wine.INSTEAD has."""
    folder = OUT / "objects" / unit
    folder.mkdir(parents=True, exist_ok=True)
    out, untouched = folder / f"{unit}.obj", cc.BASE / f"{unit}.obj"
    try:
        cc.compile_to(out, unit, cc.flags_of(unit), more=cc.names_more(unit))
    except SystemExit as error:
        return [Fault("does not compile", str(error).splitlines()[-1])]
    original = class_order.originals()[unit]
    known = {fault for fault in class_order.faults(untouched, original) if fault.kind == OTHER}
    found = [fault for fault in class_order.faults(out, original) if fault not in known]
    ours, theirs = (class_order.shapes(class_order.pieces(coff.Coff.read(path))) for path in (out, untouched))
    return found + [Fault(CODE, name) for name in sorted({name for name, *_ in (ours - theirs) | (theirs - ours)})[:1]]


def attempts(rows: list[Row], tries: int) -> Iterator[Row]:
    """Compile the states of each unit in turn, one of every unit at a time, until its object has everything."""
    files = OUT / "files"
    files.mkdir(parents=True, exist_ok=True)
    for _ in range(tries):
        now = {row.unit: row for row in rows if row.needs != "solved" and len(row.tried) < len(row.found)}
        if not now:
            return
        for name, row in now.items():
            source = sources()[name].path.name
            (files / source).write_text(with_state(name, row.found[len(row.tried)]), "latin-1", newline="")
            wine.INSTEAD[source] = str(files / source)
        try:
            wine.gather()
            with ProcessPoolExecutor(JOBS) as pool:         # each process has INSTEAD as it is now
                for row, found in zip(now.values(), pool.map(compiled, now)):
                    row.tried.append((row.found[len(row.tried)], found))
                    if not found:
                        row.needs, row.state = "solved", row.tried[-1][0]
                        yield row
        finally:
            wine.INSTEAD.clear()
            wine.gather()


# ---------------------------------------------------------------- the command
def told(results: Iterable[Result], count: int, what: str) -> Iterator[Result]:
    """The results as they come, with a line now and then for who waits."""
    start = time.monotonic()
    for at, result in enumerate(results, 1):
        if not at % 50 or at == count:
            print(f"[order] {at} of {count} units {what}, {time.monotonic() - start:.0f} s", flush=True)
        yield result


def capture(units: list[str]) -> None:
    """Record every unit whose text has changed. The toolchain and the precompiled header come first: the others need them."""
    memory.library()
    for compiler in {sources()[unit].compiler for unit in units}:
        memory.overlay(compiler)
    memory.capture(HEADER)
    with ProcessPoolExecutor(JOBS) as pool:
        for _ in told(pool.map(memory.capture, units), len(units), "recorded"):
            pass


def details(row: Row) -> None:
    print(f"[order] {row.unit}: {row.needs}; {row.conditions} conditions, {len(row.broken)} of them broken, {row.lost} without a class")
    for kind, lower, higher in row.broken:
        print(f"  {kind}: {lower} belongs below {higher}")
    if row.needs == "header":
        print("  the class with the mark is none of those that the unit names: its original reads a header more, with a class of a cache")
    for state, found in row.tried:
        print(f"  {spelled(state)}\n      " + ("the object has everything" if not found else
              "; ".join(f"{fault.kind} {fault.first}" + (f" in front of {fault.second}" if fault.second else "") for fault in found[:3])))
    for state in row.found[len(row.tried):]:
        print(f"  {spelled(state)}\n      by the calculation, not compiled")


def report(rows: list[Row]) -> None:
    needs, unexplained = Counter(row.needs for row in rows), [row for row in rows if row.unexplained]
    chances = [row.share for row in rows if row.share is not None]
    solved = [row.share for row in rows if row.share is not None and row.needs == "solved"]
    print(f"[order] {len(rows)} units: {needs['right']} right, {needs['solved']} with a state that gives everything, {needs['open']} open, "
          f"{needs['header']} that need a header more")
    if chances:
        spread = sum(share * (1 - share) for share in chances) ** 0.5
        print(f"[order] {len(chances)} units have conditions; in random states {sum(chances):.0f} of them would fulfil all, {spread:.0f} more or less"
              + (f". Of the random states of the solved ones {sum(solved) / len(solved):.0%} would do" if solved else ""))
    if unexplained:
        print("[order] neighbours in our own objects that the calculation puts the other way round: "
              + ", ".join(f"{row.unit} {row.unexplained}" for row in unexplained))
    print(f"[order] {TABLE.relative_to(ROOT)}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 order --states", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--image", type=Path, metavar="FOLDER", default=FOLDER)
    parser.add_argument("--seconds", type=float, default=60, metavar="N")
    parser.add_argument("--tries", type=int, default=8, metavar="N")
    parser.add_argument("--again", action="store_true")
    args = parser.parse_args(argv)
    if strangers := [unit for unit in args.unit if unit not in sources()]:
        raise SystemExit(f"[order] config/units.toml has no unit {', '.join(strangers)}")
    class_order.write_places(args.image)
    speaking = [unit.unit for unit in tables.link_order() if unit.unit in class_order.originals() and class_order.originals()[unit.unit].speaks]
    if silent := [unit for unit in args.unit if unit not in speaking]:
        raise SystemExit(f"[order] the original shows no order of classes in {', '.join(silent)}")
    units = args.unit or speaking
    capture(units)
    table = {row["unit"]: Row.read(row) for row in tsv.read(TABLE)} if TABLE.is_file() else {}
    done = {name for name in units if name in table and table[name].needs in ("right", "solved") and table[name].made_from == made_from(name)}
    todo = [name for name in units if name not in done or args.unit or args.again]
    todo.sort(key=lambda name: -(memory.OUT / name / "requests.bin").stat().st_size)
    with ProcessPoolExecutor(JOBS) as pool:
        before = [table[name].state if name in table else () for name in todo]
        rows = list(told(pool.map(analyse, todo, repeat(args.seconds), before), len(todo), "calculated"))
    wrong = [row for row in rows if row.found]
    print(f"[order] {len(units) - len(todo)} units as in the last run; {len(wrong)} have states to compile", flush=True)
    for row in attempts(wrong, args.tries):
        print(f"  {row.unit:<34}{spelled(row.state)}", flush=True)
    table |= {row.unit: row for row in rows}
    tsv.write(TABLE, list(Row.FIELDS), [table[name].cells() for name in speaking if name in table],
              banner="Made by `homm4 order --states`. A state is a choice and no finding: docs/matching/README.md, \"A state of the compiler\".")
    if args.unit:
        for row in rows:
            details(row)
    else:
        report([table[name] for name in speaking])
    return 0
