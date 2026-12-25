"""homm4.vc6.symbols - how many symbols stood in front of the functions that the original's units call.

Which of two operands is evaluated first can depend on a hash of the number of a called function (docs/vc6/regalloc.md).
The first pass numbers the functions of a unit in the order in which it meets them, so all of them move when the
precompiled header holds more. A function whose code changes with that is a witness: it says for which numbers of further
symbols it is exact. Each unit with such a function is compiled in every form that these pairs can take.

The trace of tools/vc6/shim.c has a line for each event, its fields parted by tabs. A NODE is the address of the tuple
or operand that a rank belongs to.

    function     NAME                                       the events of a function begin
    leaf         NODE, hash, kind of operand, then
                 kind and number of its symbol              an operand that is no expression gets its rank; kind 4 is a function
                 or NODE, kind, kind and number of a symbol       for a load (kinds 5, 6): where its address comes from
    expression   NODE, hash, opcode, NODE and rank of each operand        an expression gets its rank
    compare      NODE and rank, NODE and rank               two operands with the same demand and cost are compared

The numbers 0 to FIRST - 1 belong to functions that the compiler knows by itself; they do not move.
"""
from __future__ import annotations

import argparse
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass
from functools import cached_property
from math import prod

from homm4.compare import normalize
from homm4.core import coff, tables
from homm4.core.project import sources
from homm4.sema.function import Index
from homm4.vc6 import shim
from homm4.vc6.allocation import folded
from homm4.vc6.predict import readable

RANGE = 100_000                         # so many further symbols are tried
FIRST = 300                             # the number of the first function that a source or header declares
FUNCTION, LOADS = 4, (5, 6)             # kinds of operand
OPCODE = 0x145                          # is taken from the opcode in a hash


@dataclass(frozen=True)
class Hash:
    """The hash of an operand: a constant, and the numbers of functions, each shifted left."""
    constant: int
    functions: tuple[tuple[int, int], ...] = ()

    def shifted(self, by: int) -> Hash:
        return Hash(self.constant << by & 0xFFFF, tuple((number, to + by) for number, to in self.functions if to + by < 16))

    def value(self, more: int) -> int:
        return self.constant + sum(folded(number + more if number >= FIRST else number) << by
                                   for number, by in self.functions) & 0xFFFF


@dataclass(frozen=True)
class Tie:
    """Two operands that only their hashes order: the second is evaluated first when its hash is the larger one."""
    first: Hash
    second: Hash

    @cached_property
    def turned(self) -> bytes:
        """For each number of further symbols, whether the second one is evaluated first."""
        return bytes(self.first.value(more) < self.second.value(more) for more in range(RANGE + 1))


class Ranks:
    """The ties of a unit in which the number of a function counts, by function."""

    def __init__(self, unit: str):
        self.ties: dict[str, set[Tie]] = {}
        self.wrong: list[str] = []
        self.count: Counter = Counter()
        self.nodes: dict[str, Hash] = {}
        name = ""
        with open(shim.capture(unit) / "ranks.txt", encoding="latin-1") as file:
            for line in file:
                event, *fields = line.rstrip("\n").split("\t")
                if event == "function":
                    name = fields[0]
                elif event == "leaf":
                    self.leaf(fields)
                elif event == "expression":
                    self.expression(fields)
                elif event == "compare":
                    first, second = (self.operand(field) for field in fields)
                    self.count["comparisons"] += 1
                    if first != second and (first.functions or second.functions):
                        self.ties.setdefault(name, set()).add(Tie(first, second))

    def operand(self, text: str) -> Hash:
        """An operand by its node, when that still has the hash in the rank."""
        node, rank = text.split(" ")
        known, now = self.nodes.get(node), int(rank, 16) & 0xFFFF
        self.count["operands"] += 1
        if known and known.value(0) == now:
            return known
        self.count["operands by their hash alone"] += 1
        return Hash(now)

    def check(self, node: str, found: Hash, wanted: int, what: str) -> None:
        self.count[what] += 1
        if found.value(0) != wanted:
            self.wrong.append(f"the hash of {what} {node} is {wanted:#x}, not {found.value(0):#x}")
        self.nodes[node] = found

    def leaf(self, fields: list[str]) -> None:
        node, wanted, kind = fields[0], int(fields[1], 16), int(fields[2])
        if kind == FUNCTION:
            return self.check(node, Hash(0, ((int(fields[4]), 0),)), wanted, "functions")
        base = self.nodes.get(fields[3]) if kind in LOADS and len(fields) > 3 else None
        if base and base.functions:
            high = base.shifted(8)
            here = wanted - base.value(0) * 256
            self.nodes[node] = Hash(here + high.constant & 0xFFFF, high.functions)
        else:
            self.nodes[node] = Hash(wanted)

    def expression(self, fields: list[str]) -> None:
        constant, functions = int(fields[2], 16) - OPCODE, []
        for place, text in enumerate(fields[3:]):
            one = self.operand(text).shifted(place % 8)
            constant += one.constant
            functions += one.functions
        self.check(fields[0], Hash(constant & 0xFFFF, tuple(functions)), int(fields[1], 16), "expressions")


class Unit:
    """A unit compiled as if further symbols stood in front of it."""

    def __init__(self, unit: str, index: Index):
        self.unit, self.index = unit, index
        self.compiled = {0: normalize.of(unit, index.image)}

    def exact(self, rva: int, more: int) -> bool:
        """Whether the function is then the original's, with the same references."""
        if more not in self.compiled:
            data = shim.compile_with(self.unit, shim.UNITS / self.unit / "more.obj", VC6_RANKS="more.txt", VC6_MORE=str(more))
            self.compiled[more] = normalize.of(self.unit, self.index.image, coff.Coff.parse(data, self.unit))
        one = self.compiled[more]
        ours, theirs = one.pairs[rva], one.theirs[rva]
        mine, retail = bytearray(ours.data), bytearray(theirs.data)
        for data, fixups in ((mine, ours.fixups), (retail, theirs.fixups)):
            for fixup in fixups:
                data[fixup[0]:fixup[0] + 4] = bytes(4)
        return mine == retail and [(fixup.offset, *one.our_place(rva, ours, fixup)) for fixup in ours.fixups] \
            == [(at, *one.their_place(theirs, place, raw)) for at, _, place, raw in theirs.fixups]


@dataclass(frozen=True)
class Witness:
    unit: str
    rva: int
    name: str
    ties: int
    kept: bytes                         # for each number of further symbols, whether the function is the original's

    @property
    def share(self) -> float:
        return sum(self.kept) / len(self.kept)


def witnesses(unit: str, index: Index, count: Counter) -> Iterator[Witness]:
    """The functions that the executable has from this unit and that are exact for some of the numbers only."""
    ranks = Ranks(unit)
    if ranks.wrong:
        raise SystemExit(f"[vc6] {unit}: {ranks.wrong[0]}, and {len(ranks.wrong) - 1} more")
    count.update(ranks.count)
    compiled = Unit(unit, index)
    for rva, ours in compiled.compiled[0].pairs.items():
        ties = ranks.ties.get(ours.symbol.name)
        if not ties or tables.unit_of(rva) != unit:
            continue
        count["with ties"] += 1
        orders = list(zip(*(tie.turned for tie in ties)))       # one of its forms for each number
        first = {}
        for more, order in enumerate(orders):
            first.setdefault(order, more)
        exact = {order: compiled.exact(rva, more) for order, more in first.items()}
        count["forms"] += len(exact)
        if any(exact.values()) and not all(exact.values()):
            yield Witness(unit, rva, ours.symbol.name, len(ties), bytes(map(exact.__getitem__, orders)))
        else:
            count["never exact" if not any(exact.values()) else "exact in every form"] += 1


def ranges(kept: bytes) -> list[tuple[int, int]]:
    """The runs of numbers that are kept."""
    found, start = [], None
    for more, good in enumerate(kept + b"\0"):
        if good and start is None:
            start = more
        elif not good and start is not None:
            found.append((start, more - 1))
            start = None
    return found


def told(kept: bytes, most: int = 6) -> str:
    runs = ranges(kept)
    return ", ".join(f"{a:,} to {b:,}" if a < b else f"{a:,}" for a, b in runs[:most]) \
        + (f" and {len(runs) - most:,} more ranges" if len(runs) > most else "")


def run(args: argparse.Namespace) -> int:
    index, count, found = Index(), Counter(), []
    for unit in args.unit or [unit for unit, row in sources().items() if row.path.suffix == ".cpp"]:
        found += witnesses(unit, index, count)
    print(f"[vc6] every hash of {count['functions']:,} functions and {count['expressions']:,} expressions is worked out; "
          f"{count['comparisons']:,} comparisons")
    print(f"[vc6] {count['with ties']} functions have a pair that the number of a function can turn; compiled in {count['forms']} "
          f"forms, {count['exact in every form']} are exact in every one, {count['never exact']} in none")
    if not found:
        raise SystemExit("[vc6] no function of these units is a witness")
    names = readable({one.name for one in found})
    found.sort(key=lambda one: one.share)
    if args.table:
        print("\n".join(table(found, names, index.image.base)))
    for one in [] if args.table else found:
        print(f"{one.rva + index.image.base:#010x}  {one.unit:24} {names[one.name][:48]:48} {one.share:8.3%}  {told(one.kept, 4)}")
    print(f"[vc6] all {len(found)}: {agreement(found)}")
    if len(found) > 2:                  # so that one rare function does not pass for the evidence of all
        print(f"[vc6] without the first: {agreement(found[1:])}")
    return 0


def table(found: list[Witness], names: dict[str, str], base: int) -> list[str]:
    """The witnesses as the table of docs/vc6/state-oracle.md, by unit and address, so that two runs can be compared."""
    rows = [f"| `{one.unit}` | `{one.rva + base:#010x}` | `{names[one.name].partition('(')[0]}` | {one.share:.3%} | {told(one.kept, 3)} |"
            for one in sorted(found, key=lambda one: (one.unit, one.rva))]
    return ["| unit | address | function | of all numbers | the original's with so many symbols more |", "|:---|:---|:---|---:|:---|", *rows]


def agreement(found: list[Witness]) -> str:
    together = bytes(map(all, zip(*(one.kept for one in found))))
    chance = prod(one.share for one in found)
    return f"exact with {sum(together) / len(together):.3%} of the numbers from 0 to {RANGE:,} (by chance {chance:.3%}): {told(together)}"
