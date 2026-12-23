"""homm4.vc6.predict - what the compiler did with every call of one function, and what the original has there.

The decisions come from the trace of our source. Whether the original has a call comes from the executable: the
calls of both compiled functions are taken as addresses, never as names. An address that both call equally often
agrees. Of the others, the places are chosen that keep the calls in the order of the original.
"""
from __future__ import annotations

import argparse
import re
import subprocess
from collections import Counter
from dataclasses import dataclass

from homm4 import model
from homm4.compare import normalize
from homm4.core import coff
from homm4.sema.function import Function, Index
from homm4.vc6 import il, trace


def readable(names: set[str]) -> dict[str, str]:
    """Names as the source writes them, without parameters and without the defaults of the library's templates."""
    order = sorted(names)
    done = subprocess.run(["llvm-undname", "--no-calling-convention", "--no-access-specifier", "--no-member-type",
                           "--no-return-type", "--no-variable-type"], input="\n".join(order), capture_output=True, text=True)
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


def rows(replay: trace.Replay, names: model.Names) -> list[Row]:
    found = []
    for i, one in enumerate(replay.decisions):
        end = next((j for j in range(i + 1, len(replay.decisions)) if replay.decisions[j].depth <= one.depth),
                   len(replay.decisions))
        callee = one.call.callee
        address = names.address(callee.name) if callee else None
        found.append(Row(one, end, address if address is not None else callee.name if callee else ""))
    return found


def align(found: list[Row], original: list[int]) -> set[int]:
    """The rows that are calls in the original, when its calls keep their order: as many as possible, and of two ways
    the one that keeps more of our own calls. A row whose copy we have cannot be a call and have calls inside it."""
    width = len(original) + 1
    best = [[(0, 0)] * width for _ in range(len(found) + 1)]

    def ways(i: int, j: int) -> list[tuple[tuple[int, int], int, int]]:
        options = [(best[i + 1][j], i + 1, j)]
        if j + 1 < width:
            options.append((best[i][j + 1], i, j + 1))
            if found[i].address == original[j]:
                both, ours = best[found[i].end][j + 1]
                options.append(((both + 1, ours + bool(found[i].decision.reason)), found[i].end, j + 1))
        return options

    for i in range(len(found) - 1, -1, -1):
        for j in range(width - 1, -1, -1):
            best[i][j] = max(way[0] for way in ways(i, j))
    i, j, calls = 0, 0, set()
    while i < len(found):
        value, next_i, next_j = max(ways(i, j)[::-1], key=lambda way: way[0])
        if next_i > i and next_j > j:
            calls.add(i)
        i, j = next_i, next_j
    return calls


def compare(found: list[Row], ours: list[int | str], original: list[int]) -> dict[int | str, int]:
    """Mark the rows where the original differs; returns the calls that no row explains, by address."""
    have, want = Counter(ours), Counter(original)
    calls, open_ = align(found, original), {}
    for address in have.keys() | want.keys():
        more = want[address] - have[address]
        if not more:
            continue
        for i, row in enumerate(found):
            if row.address == address and more > 0 and i in calls and not row.decision.reason:
                row.original, more = "a call", more - 1
            elif row.address == address and more < 0 and i not in calls and row.decision.reason:
                row.original, more = "no call", more + 1
        if more:
            open_[address] = more
    return open_


class Unit:
    """The three sides of a unit: the trace of our source, our object and the original's code."""

    def __init__(self, unit: str, index: Index):
        self.unit, self.index, self.known = unit, index, trace.rules(unit)
        self.names = model.Names(unit, index.image)
        self.roots = {self.names.address(root.function.name): root for root in trace.of(unit)}
        self.object = normalize.Ourselves(coff.Coff.read(normalize.BASE / f"{unit}.obj"))
        self.ours = {self.names.address(one.symbol.name): one for one in self.object.functions}
        sizes = {rva: one.size for rva, one in index.functions.items()}
        self.theirs = normalize.retail_functions(coff.Coff.read(normalize.RAW / f"{unit}.obj"), sizes, index.image.base)

    def calls(self, rva: int) -> list[int | str]:
        """The functions that ours calls, in the order of the code."""
        found = []
        for fixup in self.ours[rva].fixups:
            if fixup.kind == coff.REL32:
                name = self.object.weak.get(fixup.symbol.name, fixup.symbol).name       # ??_E stands for ??_G
                address = self.names.address(name)
                found.append(name if address is None else address)
        return found

    def compare(self, rva: int) -> tuple[trace.Replay, list[Row], dict[int | str, int]]:
        replay = trace.Replay(self.roots[rva], self.known)
        if replay.wrong:
            raise SystemExit("[vc6] the rules do not give what the compiler did:\n  " + "\n  ".join(replay.wrong[:5]))
        found = rows(replay, self.names)
        return replay, found, compare(found, self.calls(rva),
                                      [to for _, kind, to, _ in self.theirs[rva].fixups if kind == coff.REL32])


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
        stream = il.of(unit.unit)
        body = next(body for body in stream.bodies
                    if body.name and self.function.name in (body.name, "_" + body.name, "@" + body.name))
        self.file, self.first, _ = stream.lines(body)[0]

    def name(self, row: Row) -> str:
        callee = row.decision.call.callee
        return self.short[callee.name] if callee else "(pointer)"

    def verdict(self, row: Row) -> str:
        reason, callee = row.decision.reason, row.decision.call.callee
        if reason:
            text = f"call  {reason}"
        else:
            text = f"copy  cost {callee.cost}" + (f" of {row.decision.budget}" if callee.cost > self.unit.known.free else "")
        return text + (f"    <-- the original has {row.original}" if row.original else "")

    def lines(self) -> list[str]:
        """Under each source line its calls. A copy names the calls that it still makes; its own rows are shown
        where the original differs, or all with --all."""
        found, line, i = [], None, 0
        while i < len(self.rows):
            row = self.rows[i]
            inside = self.rows[i + 1:row.end]
            if row.decision.depth == 1 and row.decision.call.line != line:
                line = row.decision.call.line
                at = self.first + line - 1
                found.append(f"{at:>5} | {il.code_line(self.file, at)}")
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
        return found


def run(args: argparse.Namespace) -> int:
    function = Function(Index(), args.target, True)
    if not function.compiled:
        raise SystemExit(f"[vc6] {function.name} [{function.unit}] has no source")
    unit = Unit(function.unit, function.index)
    if function.rva not in unit.roots or function.rva not in unit.ours:
        raise SystemExit(f"[vc6] the object of {function.unit} has no {function.name}")
    page = Page(unit, function.rva, args.all)
    known, cost, differ = unit.known, page.function.cost, sum(bool(row.original) for row in page.rows)
    print(f"[{page.short[page.function.name]} [{function.unit}] {function.score}%: cost {cost}, budget "
          f"{min(max(2 * cost, known.floor), known.cap)}; {len(unit.theirs[function.rva].data)} bytes in the original, "
          f"{len(unit.ours[function.rva].data)} in ours]")
    print("\n".join(page.lines() + page.unexplained()))
    print(f"Inlining differs at {differ} places. Begin with the first: later budgets depend on it." if differ else
          "Inlining does not explain the difference in calls." if page.open else "Inlining agrees with the original.")
    return int(bool(differ or page.open))
