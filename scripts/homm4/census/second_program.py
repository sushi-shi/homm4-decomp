"""homm4.census.second_program - which function of Complete is which in the Traditional Chinese program.

    heroes4.exe      -- census --\\        same code, found once in each --> anchors, in the order of the link
                                  +-->    between two anchors ------------> the pairs whose instructions are most alike
    cht-3.0 program  -- census --/        what equal functions refer to --> pairs of functions, variables and handlers
                                                    |
                                  build/second-target/functions.tsv, fields.tsv

Both were linked from the same objects in the same order, so a pair never crosses another one. The equal functions say the rest: the
fields of a function lead to the same things in both programs, and most votes decide. A virtual table that is found this way tells its
functions, which are often too short for anything else.

What neither can tell stands in config/retail/second-pairs.tsv: mostly the trees of RTM's own library, whose code is another one.

              Complete    a  b  c  d  e
                          |  |     |  |        c is new there or gone, or too different to tell
              Chinese     a  b     d  e
"""
from __future__ import annotations

import hashlib
import struct
from bisect import bisect_left
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from typing import NamedTuple

from homm4.census import relocs
from homm4.census.functions import Census
from homm4.core import coff, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC

FOLDER = ROOT / "build/second-target"
FUNCTIONS = FOLDER / "functions.tsv"
FIELDS = FOLDER / "fields.tsv"
PROGRAM = ROOT / SPEC["inputs"]["cht-3_0"]["path"]
FIXED = ROOT / "config/retail/second-pairs.tsv"
#: An anchor has at least this many bytes that no field covers; shorter functions are alike by chance.
ANCHOR = 48
#: Two functions less alike than this are no pair.
ALIKE = 0.35


class Field(NamedTuple):
    offset: int
    kind: int           # coff.DIR32 or coff.REL32
    place: int          # the RVA it leads to


class Program(NamedTuple):
    image: Pe
    functions: list[Function]


class Function(NamedTuple):
    rva: int
    code: bytes                     # with its switch tables; the fields are zero
    fields: tuple[Field, ...]
    steps: Counter[bytes]           # its instructions
    stub: int                       # its exception handler, or 0

    @property
    def shape(self) -> tuple[bytes, tuple[tuple[int, int], ...]]:
        return self.code, tuple((field.offset, field.kind) for field in self.fields)


def read(path: Path) -> Program:
    """A program with its functions in their order."""
    census = Census(Pe(path)).run()
    code, absolute, found = census.code, relocs.sites(census), []
    for body in sorted(census.bodies, key=lambda body: body.start):
        start, data, fields = body.start, bytearray(census.image.read(body.start, body.last - body.start)), []
        steps = [(at, code[at]) for at in sorted(body.sites)]
        for at, step in steps:
            if step.target is not None and step.size >= 5 and not start <= step.target < body.last:
                fields.append(Field(at + step.size - 4 - start, coff.REL32, step.target))
        for at in range(start, body.last - 3):
            if at in absolute:
                fields.append(Field(at - start, coff.DIR32, struct.unpack_from("<I", data, at - start)[0] - census.image.base))
        for field in fields:
            data[field.offset:field.offset + 4] = bytes(4)
        found.append(Function(start, bytes(data), tuple(sorted(fields)),
                              Counter(bytes(data[at - start:at - start + step.size]) for at, step in steps), body.stub))
    return Program(census.image, found)


def rising(places: list[int]) -> list[int]:
    """The indices of a longest rising subsequence."""
    ends: list[int] = []            # the index of the smallest last element for each length
    last: list[int] = []            # that element
    before: list[int | None] = []
    for index, place in enumerate(places):
        length = bisect_left(last, place)
        before.append(ends[length - 1] if length else None)
        ends[length:length + 1], last[length:length + 1] = [index], [place]
    chain, at = [], ends[-1] if ends else None
    while at is not None:
        chain.append(at)
        at = before[at]
    return chain[::-1]


def likeness(ours: Function, theirs: Function) -> float:
    """1 for the same code, else the share of equal instructions."""
    if ours.shape == theirs.shape:
        return 1.0
    return 2 * sum((ours.steps & theirs.steps).values()) / max(1, ours.steps.total() + theirs.steps.total())


def between(ours: list[Function], theirs: list[Function]) -> list[tuple[Function, Function]]:
    """The pairs in one gap that are together most alike, without a crossing. The cube makes one equal pair worth more than two
    that are alike by two thirds, as any two of the tiny functions are."""
    alike = [[likeness(a, b) for b in theirs] for a in ours]
    best = [[0.0] * (len(theirs) + 1) for _ in range(len(ours) + 1)]
    for i in reversed(range(len(ours))):
        for j in reversed(range(len(theirs))):
            pair = alike[i][j] ** 3 + best[i + 1][j + 1] if alike[i][j] > ALIKE else 0.0
            best[i][j] = max(best[i + 1][j], best[i][j + 1], pair)
    found, i, j = [], 0, 0
    while i < len(ours) and j < len(theirs):
        if best[i][j] == best[i + 1][j]:
            i += 1
        elif best[i][j] == best[i][j + 1]:
            j += 1
        else:
            found.append((ours[i], theirs[j]))
            i, j = i + 1, j + 1
    return found


def in_order(ours: list[Function], theirs: list[Function]) -> dict[int, int]:
    """Function of Complete -> function there, by code and order alone."""
    once = [{shape: index for index, function in enumerate(side) if (shape := function.shape) and count[shape] == 1
             and len(function.code) - 4 * len(function.fields) >= ANCHOR}
            for side in (ours, theirs) for count in [Counter(function.shape for function in side)]]
    anchors = [(once[0][shape], once[1][shape]) for shape in once[0].keys() & once[1].keys()]
    anchors.sort()
    anchors = [anchors[index] for index in rising([there for _, there in anchors])]
    pairs, last = [], (-1, -1)
    for here, there in [*anchors, (len(ours), len(theirs))]:
        pairs += between(ours[last[0] + 1:here], theirs[last[1] + 1:there])
        if here < len(ours):
            pairs.append((ours[here], theirs[there]))
        last = here, there
    return {a.rva: b.rva for a, b in pairs}


def parts(ours: Function | None, pair: Function | None, other: Function | None) -> bool:
    """Whether `other` in place of `pair` would part two functions with the same code."""
    return None not in (ours, pair, other) and ours.shape == pair.shape != other.shape


def entries(program: Program, starts: dict[int, Function], table: int) -> list[int]:
    """The functions that a virtual table names, from its first entry to the first dword that is none."""
    found, section = [], program.image.section_at(table)
    if section is None or program.image.in_text(table):
        return found
    for at in range(table, section.rva + section.stored - 3, 4):
        if (rva := program.image.dword(at) - program.image.base) not in starts:
            break
        found.append(rva)
    return found


def refine(ours: Program, theirs: Program, pairs: dict[int, int], fixed: dict[int, int | None]) -> dict[int, int]:
    """Correct and complete the pairs by what equal functions refer to; everything of Complete -> its place there.

    Short functions are alike by chance, and one in a wrong pair speaks for a wrong place. So a function has as many votes as bytes
    that no field covers, and it takes more than two such short ones to part a pair with the same code. No vote changes a pair of
    `fixed`; one that most votes contradict is reported."""
    here, there = ({function.rva: function for function in side.functions} for side in (ours, theirs))
    if wrong := [rva for rva, place in fixed.items() if rva not in here or place is not None and place not in there]:
        raise SystemExit(f"[second-target] {FIXED.name}: no function starts at " + ", ".join(map(hex, wrong)))

    def settled(found: dict[int, int]) -> dict[int, int]:
        return {rva: place for rva, place in (found | fixed).items() if place is not None}

    pairs = settled(pairs)
    data: dict[int, int] = {}
    while True:
        votes: dict[int, Counter[int]] = defaultdict(Counter)
        for a, b in data.items():
            one, other = entries(ours, here, a), entries(theirs, there, b)
            if len(one) == len(other):
                for mine, their in zip(one, other):
                    votes[mine][their] += 2 * ANCHOR
        for a, b in pairs.items():
            one, other = here[a], there[b]
            if one.stub and other.stub:
                votes[one.stub][other.stub] += ANCHOR
            if one.shape == other.shape:
                weight = len(one.code) - 4 * len(one.fields)
                for mine, their in zip(one.fields, other.fields):
                    votes[mine.place][their.place] += weight
        places = {place: count.most_common(1)[0] for place, count in votes.items()}
        places = {place: winner for place, (winner, number) in places.items() if 2 * number > votes[place].total()
                  and (number >= 2 * ANCHOR or not parts(here.get(place), there.get(pairs.get(place)), there.get(winner)))}
        better = settled(pairs | {a: b for a, b in places.items() if a in here and b in there})
        tables = {a: b for a, b in places.items() if not ours.image.in_text(a)}
        if (better, tables) == (pairs, data):
            for rva, place in fixed.items():
                if rva in places and places[rva] != place:
                    print(f"[second-target] {FIXED.name}: {rva:#x} has {hex(place) if place is not None else 'no pair'}, but equal functions "
                          f"of both programs lead to {places[rva]:#x}", flush=True)
            return {rva: place for rva, place in (places | pairs).items() if fixed.get(rva, place) is not None}
        pairs, data = better, tables


def fixed_pairs() -> dict[int, int | None]:
    """The pairs of the table; None where there is no such function."""
    return {int(row["rva"], 16): None if row["there"] == "-" else int(row["there"], 16) for row in tsv.read(FIXED)}


def key() -> str:
    parts = (Path(__file__), PROGRAM, VIEW, FIXED)
    return " ".join(hashlib.sha256(path.read_bytes()).hexdigest() for path in parts)


def refresh() -> None:
    """Write both tables, unless they were made from these programs already. Takes about two minutes."""
    if not PROGRAM.is_file():
        row = SPEC["inputs"]["cht-3_0"]
        raise SystemExit(f"[second-target] {row['path']} is missing: `homm4 init {row['option']} FILE` stages the {row['name']}")
    made = f"# {key()}"
    if FIELDS.is_file() and FUNCTIONS.is_file() and FUNCTIONS.open().readline().rstrip() == made:
        return
    print("[second-target] pairing the functions of both programs: once, about two minutes", flush=True)
    with ProcessPoolExecutor(2) as pool:
        ours, theirs = pool.map(read, (VIEW, PROGRAM))
    places = refine(ours, theirs, in_order(ours.functions, theirs.functions), fixed_pairs())
    there = {function.rva: function for function in theirs.functions}
    pairs = [(function, there[places[function.rva]]) for function in ours.functions if places.get(function.rva) in there]
    home = defaultdict(list)
    for rva, place in sorted(places.items()):
        home[place].append(f"{rva:#x}")
    tsv.write(FIELDS, ["there", "offset", "kind", "place"],
              ((f"{b.rva:#x}", f"{field.offset:#x}", field.kind,
                f"+{field.place - b.rva:#x}" if b.rva <= field.place < b.rva + len(b.code)
                else ",".join(home[field.place]) if field.place in home else f"there_{field.place:x}")
               for b in sorted({b.rva: b for _, b in pairs}.values()) for field in b.fields),
              "The fields of the paired functions there. `place` is an offset in the function itself, or RVAs of Complete: several where\n"
              "the linker folded functions there that are two in Complete. `there_` and an RVA there: nothing says what it is.")
    tsv.write(FUNCTIONS, ["rva", "there", "size", "code"],
              ((f"{a.rva:#x}", f"{b.rva:#x}", f"{len(b.code):#x}", "same" if a.shape == b.shape else f"{likeness(a, b):.3f}")
               for a, b in pairs),
              f"{made[2:]}\nEvery function of Complete with its pair in the Traditional Chinese program. `code`: whether both have the same\n"
              "instructions, else how alike they are.")
    print(f"[second-target] {len(pairs):,} of {len(ours.functions):,} functions have a pair, "
          f"{sum(a.shape == b.shape for a, b in pairs):,} with the same code")
