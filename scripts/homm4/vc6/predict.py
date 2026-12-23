"""homm4.vc6.predict - what the compiler did with every call of one function, and what the original has there.

The decisions come from the trace of our source. Whether the original has a call comes from the executable: the
calls of both compiled functions are taken as addresses, never as names. An address that both call equally often
agrees. Of the others, the places are chosen that keep the calls in the order of the original.

A function of ours whose address is not known is compared by its code: when the original calls a function with the
same code, it is taken for that one, and the text says so.

Where the budget decided, the text says what the original must have had left there, and for the first such place how
far away ours is: in tuples of the function itself (`homm4 vc6 cb` counts them), and in sites after the place.
"""
from __future__ import annotations

import argparse
import re
import subprocess
from collections import Counter
from collections.abc import Callable
from dataclasses import dataclass

from homm4.compare import normalize
from homm4.core import coff
from homm4.sema.function import Function, Index
from homm4.vc6 import il, trace


def readable(names: set[str]) -> dict[str, str]:
    """Names as the source writes them, without parameters and without the defaults of the library's templates."""
    order = sorted(names)
    done = subprocess.run(["llvm-undname", "--no-calling-convention", "--no-access-specifier", "--no-member-type",
                           "--no-return-type", "--no-variable-type"], input="".join(f"{name}\n" for name in order),
                          capture_output=True, text=True)
    found = dict(re.findall(r"^(\S+)\n(.+)$", done.stdout, re.M))
    return {name: _short(found[name]) if name in found and name.startswith("?") else name.strip("_@").split("@")[0]
            for name in order}


def _short(text: str) -> str:
    text = re.sub(r"\b(class|struct|enum|union|std::) ?|`anonymous namespace'::", "", text)
    text = re.sub(r"std::", "", text)
    while (cut := re.sub(r", ?(char_traits|allocator|less)<[^<>]*>", "", text)) != text:
        text = cut
    text = re.sub(r"basic_string<(char|unsigned short)>", "string", text)
    depth, end = 0, len(text)                           # the parameters: the last parenthesis outside of < >
    for i in range(text.rfind(")"), -1, -1):
        depth += {")": 1, "(": -1}.get(text[i], 0)
        if depth == 0:
            end = i
            break
    return text[:end].strip()


@dataclass
class Row:
    decision: trace.Decision
    end: int                    # the row after the calls of its copy
    address: int | str          # the name, when no address is known
    original: str = ""          # what the original has instead; nothing when it agrees

    @property
    def site(self) -> trace.Site | None:
        return self.decision.call.site


def rows(replay: trace.Replay, address: Callable[[str], int | str]) -> list[Row]:
    found = []
    for i, one in enumerate(replay.decisions):
        end = next((j for j in range(i + 1, len(replay.decisions)) if replay.decisions[j].depth <= one.depth),
                   len(replay.decisions))
        found.append(Row(one, end, address(one.call.callee.name) if one.call.callee else ""))
    return found


def align(found: list[Row], original: list[int]) -> set[int]:
    """The rows that are calls in the original, when its calls keep their order. Of all ways the one that leaves the
    fewest calls of both sides without a partner, and of those the one whose changed decisions were the closest: the
    budget and the cost lie the least apart. A row that is a call in the original has no calls inside it there."""
    width = len(original) + 1
    best = [[(0, 0)] * width for _ in range(len(found) + 1)]
    best[-1] = [(width - 1 - j, 0) for j in range(width)]

    def ways(i: int, j: int) -> list[tuple[tuple[int, int], int, int]]:
        row = found[i]
        apart = abs(row.decision.budget - row.decision.call.callee.cost) if row.site else 0

        def way(next_i: int, next_j: int, alone: int, changed: int) -> tuple[tuple[int, int], int, int]:
            before = best[next_i][next_j]
            return (before[0] + alone, before[1] + changed), next_i, next_j

        called = bool(row.decision.reason)
        options = [way(i + 1, j, called, apart * called)]
        if j + 1 < width:
            options.append(way(i, j + 1, 1, 0))
            if row.address == original[j]:
                options.insert(0, way(row.end, j + 1, 0, apart * (not called)))
        return options

    for i in range(len(found) - 1, -1, -1):
        for j in range(width - 1, -1, -1):
            best[i][j] = min(way[0] for way in ways(i, j))
    i, j, calls = 0, 0, set()
    while i < len(found):
        _, next_i, next_j = min(ways(i, j), key=lambda way: way[0])
        if next_i > i and next_j > j:
            calls.add(i)
        i, j = next_i, next_j
    return calls


def compare(found: list[Row], ours: list[int | str], original: list[int], inside: Callable[[str], set]) -> dict[int | str, int]:
    """Mark the rows where the original differs; returns the calls that no row explains, by address. `inside` gives
    the addresses that a function's own code calls, with what it takes in."""
    more, calls = Counter(original), align(found, original)
    more.subtract(Counter(ours))
    for i, row in enumerate(found):
        if i in calls and not row.decision.reason and more[row.address] > 0:
            row.original = "a call"
            more[row.address] -= 1
            for one in found[i + 1:row.end]:                    # the calls of our copy, which the original has not here
                more[one.address] += bool(one.decision.reason)
    copied, end = set(), 0
    for i, row in enumerate(found):
        end = max(end, row.end) if row.original else end
        if i >= end and i not in calls and row.decision.reason and more[row.address] < 0:
            row.original = "a copy" if row.site else "no call"      # no site: there is no body to copy
            more[row.address] += 1
            copied |= inside(row.decision.call.callee.name) if row.site else set()
    return {address: count for address, count in more.items() if count and not (count > 0 and address in copied)}


class Unit:
    """The three sides of a unit: the trace of our source, our object and the original's code."""

    def __init__(self, unit: str, index: Index):
        self.unit, self.index, self.known = unit, index, trace.rules(unit)
        self.sides = normalize.of(unit, index.image)
        self.symbols = {symbol.name: symbol for symbol in self.sides.ours.object.symbols}
        self.functions = {one.symbol.name: one for one in self.sides.ours.functions}
        self.same: dict[str, int] = {}                  # our function without an address -> one with the same code
        self.roots = {self.address(root.function.name): root for root in trace.of(unit)}
        stream = il.of(unit)
        self.stream, self.bodies = stream, {}
        for body in stream.bodies:
            if body.name:                               # the second pass puts `_` or `@` in front of C names
                self.bodies |= {name: body for name in ([body.name] if body.name[0] == "?" else ["_" + body.name, "@" + body.name])}

    def address(self, name: str) -> int | str:
        """The address of a function, or its name when that is all we know."""
        symbol = self.symbols.get(name)
        rva = self.sides.address(symbol) if symbol else self.sides.names.address(name)
        return self.same.get(name, name) if rva is None else rva

    def calls(self, rva: int) -> tuple[list[int | str], list[int]]:
        """The functions that ours calls and that the original calls, in the order of the code."""
        def ours() -> list[int | str]:
            return [self.address(fixup.symbol.name) for fixup in self.sides.pairs[rva].fixups if fixup.kind == coff.REL32]

        original = [place for _, kind, place, _ in self.sides.theirs[rva].fixups if kind == coff.REL32]
        only = [place for place in dict.fromkeys(original) if place not in ours() and place in self.index.functions]
        for name in {one for one in ours() if isinstance(one, str)} & self.functions.keys():
            same = [place for place in only
                    if self.sides.same_code(self.functions[name], place, self.index.functions[place].size) is None]
            if len(same) == 1:
                self.same[name] = same[0]
        return ours(), original

    def inside(self, name: str) -> set[int | str]:
        """The addresses of the functions that a body names, and of those that these name."""
        seen, open_ = set(), [name]
        while open_:
            body = self.bodies.get(open_.pop())
            for one in body.counted if body else []:
                if one.opcode == il.FUNCTION:
                    callee = self.stream.names.get(one.operands[0][1], "")
                    if callee and callee not in seen:
                        seen.add(callee)
                        open_.append(callee)
        return {self.address(callee) for callee in seen}

    def compare(self, rva: int) -> tuple[trace.Replay, list[Row], dict[int | str, int]]:
        replay = trace.Replay(self.roots[rva], self.known)
        if replay.wrong:
            raise SystemExit("[vc6] the rules do not give what the compiler did:\n  " + "\n  ".join(replay.wrong[:5]))
        ours, original = self.calls(rva)
        found = rows(replay, self.address)
        return replay, found, compare(found, ours, original, self.inside)


# ---------------------------------------------------------------- the command
class Page:
    """The text about one function."""

    def __init__(self, unit: Unit, rva: int, everything: bool):
        self.unit, self.rva, self.everything = unit, rva, everything
        self.replay, self.rows, self.open = unit.compare(rva)
        self.function = self.replay.root.function
        self.short = readable({row.decision.call.callee.name for row in self.rows if row.decision.call.callee}
                              | {address if isinstance(address, str) else unit.index.title(address) for address in self.open}
                              | {self.function.name})
        self.file, self.first, _ = unit.stream.lines(unit.bodies[self.function.name])[0]

    def name(self, row: Row) -> str:
        callee = row.decision.call.callee
        return self.short[callee.name] if callee else "(pointer)"

    def verdict(self, row: Row) -> str:
        reason, callee, free = row.decision.reason, row.decision.call.callee, self.unit.known.free
        if reason:
            text = f"call  {reason}"
        else:
            text = f"copy  cost {callee.cost}" + (f" of {row.decision.budget}" if callee.cost > free else "")
        if row.original:
            text += f"    <-- the original has {row.original}"
            if self.by_budget(row):
                text += f": budget {'below ' if row.original == 'a call' else ''}{callee.cost}" + (
                    " or more" if row.original == "a copy" else "")
        return text

    def by_budget(self, row: Row) -> bool:
        """Whether the original has something else here because it had another budget left."""
        return bool(row.original and row.site and row.decision.call.callee.cost > self.unit.known.free)

    def distance(self) -> str | None:
        """How far the first place that the budget decided is from the decision of the original."""
        at = next((i for i, row in enumerate(self.rows) if self.by_budget(row)), None)
        if at is None:
            return None
        row, known, cost = self.rows[at], self.unit.known, self.function.cost
        path = [one for i, one in enumerate(self.rows[:at]) if one.end > at] + [row]        # the copies around it
        steps, whole = [], min(max(2 * cost, known.floor), known.cap)
        for one in path:
            own = one.decision.call.callee.cost
            steps.append((whole - one.decision.budget, own if own > known.free else 0, one.site.left))
            whole = int((one.decision.budget - steps[-1][1]) / one.site.left)

        def fits(tuples: int, sites: int) -> bool:
            left = min(max(2 * (cost + tuples), known.floor), known.cap)
            for i, (before, own, others) in enumerate(steps):
                left -= before
                if i + 1 < len(steps):
                    left = int((left - own) / max(1, others + (sites if i == 0 else 0)))
            return left >= row.decision.call.callee.cost

        copy = row.original == "a copy"
        tuples = next((n for n in range(1, 2000) if fits(n if copy else -n, 0) == copy), None)
        sites = next((n for n in range(1, 60) if fits(0, -n if copy else n) == copy), None) if len(path) > 1 else None
        ways = [f"{tuples} {'more' if copy else 'fewer'} tuples in the function itself" if tuples else "",
                f"{sites} {'fewer' if copy else 'more'} site{'s' * (sites > 1)} after line {self.line(path[0])}" if sites else ""]
        return (f"The budget of line {self.line(path[0])} would be enough" if copy else
                f"The budget of line {self.line(path[0])} would be used up") + f" with {' or '.join(filter(None, ways))}." \
            if any(ways) else None

    def line(self, row: Row) -> int:
        return self.first + max(row.decision.call.line, 1) - 1

    def lines(self) -> list[str]:
        """Under each source line its calls. A copy names the calls that it still makes; its own rows are shown
        where the original differs, or all with --all."""
        found, line, i = [], None, 0
        while i < len(self.rows):
            row = self.rows[i]
            inside = self.rows[i + 1:row.end]
            if row.decision.depth == 1 and self.line(row) != line:
                line = self.line(row)
                found.append(f"{line:>5} | {il.code_line(self.file, line)}" if line > 0 else "      (made by the compiler)")
            different = any(one.original for one in inside)
            calls = Counter(self.name(one) for one in inside if one.decision.reason)
            shown = f"        {'  ' * (row.decision.depth - 1)}{self.name(row)}"
            found.append(f"{shown:<56} {self.verdict(row)}" + ("; calls " + ", ".join(
                name + (f" {count}x" if count > 1 else "") for name, count in calls.items())
                if calls and not different and not self.everything else ""))
            i = i + 1 if different or self.everything else row.end
        return found

    def unexplained(self) -> list[str]:
        found = []
        for address, more in sorted(self.open.items(), key=str):
            known = isinstance(address, int)
            name = self.short[self.unit.index.title(address) if known else address]
            where = f"{address + self.unit.index.image.base:#x}" if known else "no address: see `homm4 sema diff`"
            found.append(f"  the original has {abs(more)} {'more' if more > 0 else 'fewer'} call{'s' * (abs(more) > 1)} "
                         f"of {name} ({where}), and no place above explains it")
        used = {row.decision.call.callee.name for row in self.rows if row.decision.call.callee} & self.unit.same.keys()
        return found + [f"  {self.short[name]}: no address is known for ours, but {self.unit.same[name] + self.unit.index.image.base:#x} "
                        f"has the same code: {self.unit.index.title(self.unit.same[name])}" for name in sorted(used)]


def run(args: argparse.Namespace) -> int:
    function = Function(Index(), args.target, True)
    if not function.compiled:
        raise SystemExit(f"[vc6] {function.name} [{function.unit}] has no source")
    unit = Unit(function.unit, function.index)
    if function.rva not in unit.roots or function.rva not in unit.sides.pairs:
        raise SystemExit(f"[vc6] the object of {function.unit} has no {function.name}")
    page = Page(unit, function.rva, args.all)
    known, cost, differ = unit.known, page.function.cost, sum(bool(row.original) for row in page.rows)
    print(f"[{page.short[page.function.name]} [{function.unit}] {function.score}%: cost {cost}, budget "
          f"{min(max(2 * cost, known.floor), known.cap)}; {len(unit.sides.theirs[function.rva].data)} bytes in the original, "
          f"{len(unit.sides.pairs[function.rva].data)} in ours]")
    print("\n".join(page.lines() + page.unexplained()))
    if way := page.distance():
        print(way)
    budget = sum(page.by_budget(row) for row in page.rows)
    print("The calls agree with the original." if not differ and not page.open else
          f"The calls differ at {differ} place{'s' * (differ != 1)}, {budget} of them decided by the budget."
          + " Begin with the first: later budgets depend on it." * (budget > 1))
    return int(bool(differ or page.open))
