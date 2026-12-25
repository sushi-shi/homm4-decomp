"""homm4.vc6.states - which decisions of the compiler make a function another one than the original?

The second pass compiles a function again from its saved streams, behind the one that it was compiled behind, and the
shim takes some of its decisions differently (`Force`). First the calls are brought to those of the original, then
every decision that homm4.vc6.registers sees to differ is tried alone. The few that bring the function nearest to the
original stay, and from each of them it goes on, until the function is the original's or nothing helps.

    unit        what stands in front of the function in its unit decides: nothing in the function itself
    one         one decision of the compiler inside of the function, and everything else follows from it
    some        two or more of them
    source      no decision that the tool knows brings the original; `where` is the first instruction that still differs

The same source gives the same decisions, so with each of these answers the source still lacks something.

An object made this way is only looked at here: it is no evidence of a match, and nothing of it is kept.

    build/vc6/units/<unit>/il* --C2 with VC6_FORCE--> build/vc6/states/<address>/<n>/     thrown away
                                                      build/vc6/states/<address>.json     what was found
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import time
from collections import Counter
from collections.abc import Iterable
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor, as_completed
from dataclasses import asdict, dataclass, field
from difflib import SequenceMatcher
from functools import cache, cached_property
from pathlib import Path

from homm4.compare import normalize
from homm4.compile import cc
from homm4.core import coff, tables
from homm4.core.project import sources
from homm4.sema.function import Index
from homm4.vc6 import allocation, flow, places, predict, registers, shim
from homm4.vc6.allocation import CONSTANT, NAMES, PARAMETER, Choice

OUT = places.OUT / "states"
STEPS, WIDTH = 10, 3                    # so many decisions are changed at most, and so many states followed at a time
JOBS, TOGETHER = 7, 2                   # functions at a time, and compiles of each
FIRST = 8                               # so many of the differing decisions of a kind are tried
RUNS = 300                              # compiles for a function; what is found by then is the answer
NEAR = 0.002                            # a state may be so much less alike than the best and is still followed
LISTS = 64                              # the compiler keeps constants in so many lists


@dataclass(frozen=True)
class Force:
    """A decision that is taken differently: a line of the file for tools/vc6/shim.c, and what it says."""
    kind: str
    a: int = 0
    b: int = 0
    says: str = ""
    unit: bool = False                  # what stands in front of the function decides it


@dataclass
class State:
    """The function, compiled with some decisions changed."""
    forces: tuple[Force, ...]
    ours: normalize.Ours | None
    alike: float = 0.0                  # share of the instructions that are the original's, to the register
    exact: bool = False
    folder: Path | None = None


@dataclass
class Verdict:
    unit: str
    name: str
    title: str
    found: str                          # `unit`, `one`, `some`, `source`, `exact`
    forces: list[Force] = field(default_factory=list)
    others: list[Force] = field(default_factory=list)       # each of them does the same as the last one of these
    before: float = 0.0
    after: float = 0.0
    where: str = ""
    calls: str = ""                     # that nobody can explain
    runs: int = 0


def texts(side: normalize.Ours | normalize.Theirs) -> list[str]:
    data = bytearray(side.data)
    for fixup in side.fixups:
        data[fixup[0]:fixup[0] + 4] = bytes(4)
    return [one.text if one.text[0] != "j" else one.text.split(" ")[0] for one in registers.instructions(bytes(data), side.fixups)]


class Later(Exception):
    """The time is over; what was compiled is kept."""


class Bench:
    """One function between the saved streams of its unit and the original."""

    def __init__(self, unit: predict.Unit, rva: int, given: tuple[Force, ...] = (), until: float = float("inf")):
        """`given` is changed in every state, and nobody is told: so the search can be tried on an exact function."""
        self.until = until
        self.unit, self.rva, self.given, self.others = unit, rva, given, []
        self.theirs, self.name = unit.sides.theirs[rva], unit.sides.pairs[rva].symbol.name
        self.wanted, self.runs = texts(self.theirs), 0
        self.folder = OUT / f"{rva + unit.index.image.base:#x}"
        self.kept = self.folder / key(unit.unit)            # objects of a search that ran out of time
        for old in self.folder.glob("*"):
            if old != self.kept:
                shutil.rmtree(old)
        self.kept.mkdir(parents=True, exist_ok=True)
        self.streams, self.alone, self.useless = shim.capture(unit.unit), "", set()
        before = functions(unit.unit)[self.name]
        self.alone = "".join(f"{name}\tonly\n" for name in (before, self.name) if name)
        plain, direct = self.compile((), ()).ours, unit.sides.pairs[rva]
        if plain is None or plain.data != direct.data:
            self.alone = ""             # then the whole unit is compiled each time

    def compile(self, forces: tuple[Force, ...], given: tuple[Force, ...] | None = None, **traces: str) -> State:
        self.runs += 1
        folder = self.folder / str(self.runs)
        folder.mkdir(parents=True)
        for stream in shim.STREAMS:
            (folder / stream).symlink_to(self.streams / stream)
        given = self.given if given is None else given
        lines = "".join(f"{self.name}\t{one.kind}\t{one.a}\t{one.b}\n" for one in given + forces)
        text = self.alone + lines or f"{self.name}\tnothing\n"
        (folder / "force.txt").write_text(text)
        made = self.kept / hashlib.sha256("\n".join([*traces.values(), text]).encode()).hexdigest()
        if not (made / "v.obj").is_file():
            if time.monotonic() > self.until:
                raise Later
            data = shim.compile_with(self.unit.unit, folder / "v.obj", VC6_FEED="il", VC6_FORCE="force.txt", **traces)
            made.mkdir(exist_ok=True)
            for name in traces.values():
                shutil.copyfile(folder / name, made / name)
            (made / "v.obj").write_bytes(data)              # last: it says that all is there
        for name in traces.values():
            shutil.copyfile(made / name, folder / name)
        data = (made / "v.obj").read_bytes()
        ours = next((one for one in normalize.Ourselves(coff.Coff.parse(data, self.unit.unit)).functions
                     if one.symbol.name == self.name), None)
        state = State(forces, ours, folder=folder)
        if ours:
            state.exact = flow.same(ours, self.theirs)
            matcher = SequenceMatcher(None, texts(ours), self.wanted, autojunk=False)
            state.alike = 1.0 if state.exact else min(matcher.ratio(), 0.99999)
        return state

    def nearest(self, tried: Iterable[tuple[Force, ...]], known: list[State]) -> list[State]:
        """Some of the states, the nearest first, those that are known already among them."""
        found = {one.ours.data: one for one in known}
        self.others = []
        with ThreadPoolExecutor(TOGETHER) as pool:
            for state in pool.map(self.compile, dict.fromkeys(tried)):
                shutil.rmtree(state.folder)
                if state.alike < known[0].alike - NEAR:
                    self.useless.add(state.forces[-1])
                if state.ours and (state.ours.data not in found or len(state.forces) < len(found[state.ours.data].forces)):
                    found[state.ours.data] = state
                elif state.exact:
                    self.others.append(state.forces[-1])
        states = sorted(found.values(), key=lambda one: (-one.exact, -one.alike, len(one.forces)))
        said = {one.says for one in states[0].forces}
        self.others = list({one.says: one for one in self.others if one.says not in said}.values()) if states[0].exact else []
        return states[:1] if states[0].exact else [one for one in states[:WIDTH] if one.alike > states[0].alike - NEAR]

    # ---- the calls

    def calls(self) -> list[tuple[Force, ...]]:
        """What gives the function the calls of the original, by the rules of the inline pass."""
        replay, rows, more, attempts = self.unit.compare(self.rva)
        self.more = ", ".join(f"{number:+} {title(name) if isinstance(name, str) else title(self.unit.index.title(name))}"
                              for name, number in list(more.items())[:4])
        if attempts is None or not any(row.original for row in rows):
            return []
        found: list[tuple[Force, ...]] = []
        if attempts.whole:
            fits = sorted(one.number for one in attempts.ways["tuples"] if one.marks == attempts.whole.marks)
            for sign in (1, -1):
                some = [number for number in fits if number * sign > 0]
                if some:
                    says = f"{abs(min(some, key=abs))} to {abs(max(some, key=abs))} tuples {'more' if sign > 0 else 'fewer'} in the function"
                    found += [(Force("cost", number, says=says),) for number in {some[0], some[len(some) // 2], some[-1]}]
        sites, at = {}, 0
        for i, row in enumerate(rows):
            if row.decision.left:
                sites[i], at = at, at + 1
        for i, row in enumerate(rows):
            if row.original and i in sites:
                found.append((Force("site", sites[i], int(row.original == "a copy"),
                                    f"{row.original} of {title(row.decision.call.callee.name)} at line {row.decision.call.line}"),))
                break
        return found

    # ---- registers, the frame, jumps

    def decisions(self, now: State) -> list[tuple[Force, ...]]:
        """The state with one decision more."""
        page = self.page(now)
        some = [*self.groups(page), *self.temporaries(page), *self.frame(page), *self.operands(page), *self.joins(page)]
        if not now.forces or now.forces[-1].kind in ("cost", "site"):
            some += self.unit_states(page)
        return ([now.forces + (one,) for one in some if one not in now.forces and one not in self.useless]
                + [now.forces + both for both in self.twice(page) if not set(both) & set(now.forces)])

    def page(self, now: State) -> registers.Page:
        """The state again, with the trace of its registers."""
        state = self.compile(now.forces, VC6_REGISTERS="registers.txt", VC6_FLOW="flow.txt")
        text = (state.folder / "registers.txt").read_text("latin-1")
        begin = next(at for at in _starts(text) if text[at:text.index("\n", at)].split("\t")[2] == self.name)
        end = text.find("\nfunction\t", begin) + 1 or len(text) - len("end\n")
        replay = allocation.Replay(text[begin:end] + "end\n", self.order)
        jumps = flow.Replay((state.folder / "flow.txt").read_text("latin-1")).functions
        self.jumps = next(one for one in jumps if one.name == self.name).decisions
        shutil.rmtree(state.folder)
        page = registers.Page(replay.functions[0], *(registers.instructions(side.data, side.fixups) for side in (state.ours, self.theirs)), 1)
        page.order = self.order
        return page

    @cached_property
    def order(self) -> tuple[int, ...]:
        return allocation.order(sources()[self.unit.unit].compiler)

    def groups(self, page: registers.Page) -> Iterable[Force]:
        choices = page.one.choices
        for choice in [one for one in choices if page.differs(one)][:FIRST]:
            wanted = page.original(choice)
            if wanted in choice.group.left:
                yield Force("color", choices.index(choice), wanted, f"{page.title(choice)}: {NAMES[wanted]} for {NAMES[choice.register]}")
            for first, second in self.orders(page, choice, wanted):
                says = f"{page.title(first)} (priority {first.priority}) before {page.title(second)} ({second.priority})"
                if first.priority == second.priority:
                    yield Force("place", first.group.number, second.place + 1, says)
                else:
                    yield Force("priority", first.group.number, second.priority + 1, says)
                    yield Force("priority", second.group.number, first.priority - 1, says)
        for choice in [one for one in choices if page.differs(one)][:3]:
            yield Force("priority", choice.group.number, min(one.priority for one in choices) - 1, f"{page.title(choice)} (priority {choice.priority}) after all others")
        lines = self.lines(page)
        for choice in [one for one in choices if page.original(one) is None and self.line_of(page, one) in lines][:3]:
            for register in choice.group.left:
                if register != choice.register:
                    yield Force("color", choices.index(choice), register, f"{page.title(choice)}: {NAMES[register]} for {NAMES[choice.register]}")

    @staticmethod
    def orders(page: registers.Page, choice: Choice, wanted: int) -> list[tuple[Choice, Choice]]:
        """Which of two groups that live at the same time might have come first in the original: this one, before those that
        took the register that it has there; before this one those that have there the register that this one took; or this
        one and its neighbours, since a group whose code changed much is compared with the wrong register."""
        choices, near = page.one.choices, {one.number for one in choice.near}
        at = choices.index(choice)
        took = [one for one in choices[:at] if one.register == wanted and choice.group.number in {other.number for other in one.near}]
        late = [one for one in choices[at + 1:] if one.group.number in near and page.original(one) == choice.register]
        before = [one for one in choices[:at] if one.group.number in near][-1:]
        after = [one for one in choices[at + 1:] if one.group.number in near][:1]
        return [(choice, one) for one in took[-2:] + before] + [(one, choice) for one in late[:3] + after]

    def temporaries(self, page: registers.Page) -> Iterable[Force]:
        """The turn of EAX, ECX and EDX, and the values that are taken out of an instruction, where the original has another
        register or, in the first lines with a difference, nothing to compare."""
        requests, splits, lines = page.one.requests, page.one.splits, self.lines(page)

        def due(some: list) -> list:
            known = [one for one in some if page.differs(one)][:3]
            return known + [one for one in some if page.original(one) is None and self.line_of(page, one) in lines][:3]

        turns = due(requests)
        if turns:       # one before them can have moved the turn and kept its register
            at = min(map(requests.index, turns))
            turns += requests[max(at - 2, 0):at]
        for request in turns:
            for place in range(3):
                if place != request.cursor:
                    had = f", not of {NAMES[self.order[request.cursor]]}" if request.cursor < 3 else ""
                    yield Force("turn", requests.index(request), place,
                                f"{page.name(request.symbol, request.register)}: the turn of {NAMES[self.order[place]]}{had}")
        gone = [one for one in splits if (one.symbol, one.register) not in page.shown]      # and put back where it was
        for split in due(splits) or gone[:FIRST]:
            wanted = page.original(split)
            for place, register in enumerate(self.order):
                if register == wanted or wanted is None and register != split.register:
                    yield Force("taken", split.look, place - 1 if place else len(self.order) - 1,
                                f"{page.name(split.symbol, split.register)}, taken out: {NAMES[register]} for {NAMES[split.register]}")

    @staticmethod
    def line_of(page: registers.Page, one: Choice | allocation.Request | allocation.Split) -> int:
        symbol = one.variable.symbol if isinstance(one, Choice) else one.symbol
        return page.shown.get((symbol, one.register), (0,))[0]

    @staticmethod
    def lines(page: registers.Page) -> list[int]:
        """The first lines with a difference."""
        found = {page.rows.get(page.ours[max(min(i1, len(page.ours) - 1), 0)].offset, (0,))[0]
                 for what, i1, *_ in page.blocks if what != "equal"}
        found |= {page.rows.get(mine.offset, (0,))[0] for mine, other in page.pairs if mine.parts != other.parts}
        return sorted(found)[:FIRST]

    def frame(self, page: registers.Page) -> Iterable[Force]:
        """The places of values that lie elsewhere in the original: against the place that is there, or against one whose
        place nobody knows (a parameter that never leaves its register has one too)."""
        one, homes = page.one, page.homes
        for value in page.moved()[:FIRST]:
            there, title, at = homes[value.variable.symbol][1], page.place(value), one.values.index(value)
            mine = one.bins.index(page.bin(value))
            unknown = []
            for j, bin in enumerate(one.bins):
                inside = [other for other in one.values if other.number in bin.values]
                homes_ = {homes[other.variable.symbol][0] for other in inside
                          if other.variable.symbol in homes and other.variable.kind != PARAMETER}
                # places of other sizes that change places give offsets that neither had: the neighbours, too
                if j != mine and (there in homes_ or not homes_ or abs(j - mine) == 1 and one.bins[j].bytes != one.bins[mine].bytes):
                    names = ", ".join(page.place(other) for other in inside) or "an empty place"
                    force = Force("exchange", mine, j, f"the place of {title} before that of {names}")
                    if homes_:
                        yield force
                    else:
                        unknown.append(force)
            yield from unknown[:FIRST]
            for other in one.values[:at]:
                if ((other.bytes == value.bytes or other.number in one.bins[mine].values)
                        and PARAMETER not in (value.variable.kind, other.variable.kind)):
                    yield Force("first", value.number, other.number, f"{title} before {page.place(other)}")

    def operands(self, page: registers.Page) -> Iterable[Force]:
        """Operations in the first lines with a difference whose operands only a hash orders."""
        lines, found = self.lines(page), {}
        for pair in page.one.pairs:
            first, second = pair.first, pair.second
            if pair.line in lines and first.rank >> 16 == second.rank >> 16 and first.rank != second.rank:
                found.setdefault((first.rank, second.rank), Force(
                    "operands", first.rank, second.rank, f"the operands of line {pair.line} change places: {first.name or first.what} "
                    f"({first.number}) and {second.name or second.what} ({second.number})", "c" in (first.what, second.what)))
        return list(found.values())[:12]

    def twice(self, page: registers.Page) -> Iterable[tuple[Force, ...]]:
        """The same for operations that the compiler orders twice, before and after it finds the values that it has already."""
        lines, found = self.lines(page), {}
        for pair in page.one.pairs:
            if pair.line in lines:
                found.setdefault((pair.line, pair.opcode, pair.first.what, pair.first.name, pair.second.what, pair.second.name), []).append(pair)
        for (line, *_), pairs in found.items():
            if len(pairs) == 2 and pairs[1].first.rank >> 16 == pairs[1].second.rank >> 16:
                yield tuple(Force("operands", pair.first.rank, pair.second.rank, f"the operands of line {line} change places, {when}",
                                  "c" in (pair.first.what, pair.second.what)) for pair, when in zip(pairs, ("the first time", "the second time")))

    def joins(self, page: registers.Page) -> Iterable[Force]:
        if [one.text for one in page.ours if one.text[0] == "j"] == [one.text for one in page.theirs if one.text[0] == "j"]:
            return
        yield Force("before", says="the function before has the other kind of frame", unit=True)
        count = dict.fromkeys(("end", "front", "fall", "exit"), 0)
        for one in self.jumps:
            at = count[one.what]
            count[one.what] += 1
            if one.what == "end" and one.outcome in ("joined", "too small") and one.limit:
                yield Force("end", at, int(one.outcome != "joined"), f"equal ends of lines {one.line} and {one.other}, {one.bytes[0]} bytes: "
                            + ("left" if one.outcome == "joined" else "joined"))
            elif one.what == "fall" and one.outcome == "joined":
                yield Force("fall", at, says=f"the end of line {one.line}, equal to the code in front of its label: left")
            elif one.what == "exit" and one.limit and one.bytes[0] < 40:
                yield Force("exit", at, int(one.outcome != "copied"), f"the exit of line {one.line}, {one.bytes[0]} bytes: "
                            + ("left" if one.outcome == "copied" else "copied"))

    def unit_states(self, page: registers.Page) -> Iterable[Force]:
        """What else the unit in front of the function can change."""
        yield Force("phase", says="a condition whose outcome is known from the start is taken out later, or sooner", unit=not functions(self.unit.unit)[self.name])
        ties = [(one, other) for one, other in zip(page.one.choices, page.one.choices[1:])
                if (one.priority, one.place) == (other.priority, other.place) and CONSTANT in (one.variable.kind, other.variable.kind)]
        if ties:
            yield from self.symbols()

    @staticmethod
    def symbols() -> Iterable[Force]:
        for more in range(1, LISTS):
            yield Force("symbols", more, says=f"{more} variables more in front of the function", unit=True)

    # ---- the search

    def search(self) -> Verdict:
        index = self.unit.index
        now = self.compile(())
        verdict = Verdict(self.unit.unit, self.name, index.title(self.rva), "exact", before=now.alike)
        if not now.exact:
            states = self.nearest(self.calls(), [now])
            verdict.calls, done = self.more, set()
            for _ in range(STEPS):
                if states[0].exact:
                    break
                known, fresh = states, [one for one in states if id(one) not in done]
                done |= {id(one) for one in fresh}
                states = self.nearest([more for one in fresh for more in self.decisions(one)], known)
                if not states[0].exact and all(id(one) in done for one in states) or self.runs > RUNS:
                    break
            if not states[0].exact and self.runs + LISTS <= RUNS:       # a static of a copied function shows no tie of its own
                states = self.nearest([states[0].forces + (one,) for one in self.symbols()], states)
            now, others = states[0], self.others
            now = self.fewer(now)
            verdict.forces, verdict.others = list(now.forces), others
            verdict.found = ("source" if not now.exact else "unit" if all(one.unit for one in now.forces)
                             else "one" if len(now.forces) == 1 else "some")
            if not now.exact:
                verdict.where = self.where(self.page(now))
        verdict.after, verdict.runs = now.alike, self.runs
        shutil.rmtree(self.folder, ignore_errors=True)
        return verdict

    def fewer(self, now: State) -> State:
        """Without the changes that a later one has made needless."""
        for one in now.forces[:-1]:
            state = self.compile(tuple(other for other in now.forces if other is not one))
            if (state.exact, state.alike) >= (now.exact, now.alike):
                now = state
        return now

    def where(self, page: registers.Page) -> str:
        first = next(((i1, j1) for what, i1, _, j1, _ in page.blocks if what != "equal"), None)
        if first is None:
            mine = next((mine for mine, other in page.pairs if mine.parts != other.parts), None)
            if mine is None:
                mine = next(mine for mine, other in page.pairs if mine.text != other.text)
                return f"line {self.line(page, mine.offset)}: {mine.text}, in the original to another place"
            return f"line {self.line(page, mine.offset)}: {mine.text}, in the original with another register or place"
        mine, other = (side[min(at, len(side) - 1)] for side, at in zip((page.ours, page.theirs), first))
        return f"line {self.line(page, mine.offset)}: {mine.text}, in the original {other.text}"

    def line(self, page: registers.Page, offset: int) -> int:
        body = self.unit.bodies[self.name]
        return self.unit.stream.lines(body)[0][1] + max(page.rows.get(offset, (1,))[0], 1) - 1


def _starts(text: str) -> Iterable[int]:
    at = 0 if text.startswith("function\t") else text.find("\nfunction\t") + 1
    while True:
        yield at
        at = text.find("\nfunction\t", at) + 1
        if not at:
            return


def title(name: str) -> str:
    return predict.readable({name})[name]


@cache
def functions(unit: str) -> dict[str, str | None]:
    """The functions of a unit with the one that is compiled in front of each."""
    text = (shim.capture(unit) / "registers.txt").read_text("latin-1")
    names = [text[at:text.index("\n", at)].split("\t")[2] for at in _starts(text)]
    return dict(zip(names, [None, *names]))


@cache
def key(unit: str) -> str:
    """That of the unit's streams, and the modules here."""
    return hashlib.sha256(b"".join([shim.wanted(unit).encode(), *(path.read_bytes() for path in sorted(Path(__file__).parent.glob("*.py")))])).hexdigest()


_units: dict[str, predict.Unit] = {}        # of this process


def still_open(unit: str, addresses: list[int]) -> dict[int, bool]:
    """Whether the functions differ from the original; those that the unit does not have are missing here."""
    shim.direct(unit)
    sides = normalize.of(unit, Index().image)
    return {rva: not flow.same(sides.pairs[rva], sides.theirs[rva]) for rva in addresses if rva in sides.pairs}


def examine(unit: str, rva: int, until: float) -> Verdict:
    if unit not in _units:
        _units.clear()
        _units[unit] = predict.Unit(unit, Index())
    return Bench(_units[unit], rva, until=until).search()


def text(rva: int, one: Verdict) -> str:
    lines = [f"{rva:#010x}  {one.found:7} {one.before:8.2%} {one.after:8.2%}  {one.unit:28} {title(one.name)}  ({one.runs} runs)"]
    lines += [f"    {force.kind:9} {force.says}" for force in one.forces]
    lines += [f"    or {force.kind:6} {force.says}" for force in one.others]
    lines += [f"    other calls: {one.calls}"] * bool(one.calls) + [f"    {one.where}"] * bool(one.where)
    return "\n".join(lines)


def run(args: argparse.Namespace) -> int:
    index = Index()
    base, due = index.image.base, []
    OUT.mkdir(parents=True, exist_ok=True)
    for target in args.target:
        rva = index.rva(target)
        unit = tables.unit_of(index.owner(rva))
        stored = OUT / f"{rva + base:#x}.json"
        found = json.loads(stored.read_text()) if stored.is_file() else {}
        if found.pop("key", None) == key(unit):
            found |= {name: [Force(**one) for one in found[name]] for name in ("forces", "others")}
            print(text(rva + base, Verdict(**found)))
        else:
            due.append((unit, rva))
    count, size = Counter(), {unit: sources()[unit].path.stat().st_size for unit, _ in due}
    units = sorted(size, key=size.get, reverse=True)
    for compiler in {sources()[unit].compiler for unit in units}:       # once, before several ask for it
        shim.overlay(compiler)
    for header in {cc.header_of(cc.flags_of(unit), "/Yu") for unit in units} - {None}:
        cc.compile_unit(cc.maker(header), debug=False)
    with ProcessPoolExecutor(args.jobs) as pool:
        left = {}
        for unit, found in zip(units, pool.map(still_open, units, [[rva for name, rva in due if name == unit] for unit in units])):
            left |= {rva: unit for rva, differs in found.items() if differs}
            count["exact"] += len(found) - sum(found.values())
        count["missing"] = len(due) - count["exact"] - len(left)
        for done in [pool.submit(shim.capture, unit) for unit in units if unit in left.values()]:
            done.result()
        due = [(unit, rva) for rva, unit in left.items()]
        until = time.monotonic() + args.seconds
        running = {pool.submit(examine, unit, rva, until): (unit, rva) for unit, rva in sorted(due, key=lambda one: -size[one[0]])}
        for done in as_completed(running):
            unit, rva = running[done]
            try:
                verdict = done.result()
            except Later:
                print(f"{rva + base:#010x}  more     {unit}: run the command again", flush=True)
                count["not finished"] += 1
                continue
            except (Exception, SystemExit) as error:
                print(f"{rva + base:#010x}  failed   {unit}: {type(error).__name__} {str(error)[:300]}", flush=True)
                count["failed"] += 1
                continue
            count[verdict.found] += 1
            (OUT / f"{rva + base:#x}.json").write_text(json.dumps(asdict(verdict) | {"key": key(unit)}, indent=1))
            print(text(rva + base, verdict), flush=True)
    if due:
        print("[vc6] " + ", ".join(f"{number} {name}" for name, number in count.most_common() if number))
    return 0
