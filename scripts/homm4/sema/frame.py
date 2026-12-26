"""homm4 sema frame - which locals of a function lay within 0x80 bytes of EBP in the debug build of 2002, and which further away.

    homm4 sema frame FUNCTION...
    homm4 sema frame FUNCTION --forms FILE [--form NAME]...     the forms of a file for `sema forms`, which have the head of the source

A mention of a local takes one byte for its place within 0x80 and four behind it. So where 2002 has as many calls as ours, each distance
between two calls that differs by 3, 6, 9 bytes is an equation: the mentions of the locals that lie on another side there.

    EBP                                  mov eax, [ebp-7ch]   3 bytes          distance of ours   + 3 * (far there - far here) = distance of 2002
     | row  | column | text ...  -80h |  mov eax, [ebp-84h]   6 bytes          for each local: near or far, and what lies deeper is far, too
     |<------- near ---------------->|<--- far --->

The program looks for the choice that fits all distances, or all but a few: there a statement is missing, and it says how many bytes. What it
does with the answer is yours. The place of a local comes from its scope and its name (docs/matching/README.md); behind each name stands
the bucket of the name, a higher one lies deeper:

    far now, near in 2002       a variable of a loop that was declared at the top, or a name with a lower bucket
    near now, far in 2002       a name with a higher bucket, or an inner scope
    left out, 6 bytes more      a copy, `int x = y;`
"""
from __future__ import annotations

import argparse
import struct
import sys
import time
from collections import Counter, defaultdict
from pathlib import Path
from typing import NamedTuple

import capstone
from capstone import x86

from homm4.core import coff
from homm4.sema import shape
from homm4.sema.forms import compiled, forms, in_place, of_2002, target, with_copies
from homm4.sema.function import die

DECODER = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
DECODER.detail = True
#: The records of CodeView 4 and 5 that tell of functions, blocks and locals.
FUNCTION, BLOCK, END, LOCAL = (0x0204, 0x0205, 0x100a, 0x100b), (0x0207, 0x1007), 0x0006, {0x0200: 10, 0x1006: 12}
#: Seconds for one number of distances left out, and how many choices are enough.
LIMIT, ENOUGH = 20.0, 400
#: The search goes one call deeper for each distance and for each local in it; a big function has thousands of them.
DEPTH = 100_000


class Local(NamedTuple):
    offset: int         # from EBP
    name: str
    scope: int


class Place(NamedTuple):
    """A dword of a local; that of a temporary has the name `tmp-8c`."""
    name: str
    part: int


Equation = tuple[dict[Place, int], int]         # the mentions of each place, and how many of them are far in 2002


def bucket(name: str) -> int:
    code = 0
    for one in name.encode():
        code = (code >> 4) + 4 * code + one & 0xffffffff
    return ((code >> 16) ^ (code & 0xffff)) % 16


def locals_of(object_: coff.Coff, function: str) -> list[Local]:
    """The locals of a function in an object made with /Z7."""
    for section in object_.sections:
        if not section.name.startswith(".debug$S"):
            continue
        data, names = bytes(section.data), {fixup.offset: fixup.symbol.name for fixup in section.relocations}
        at, inside, scopes, count, found = 4, False, [], 0, []
        while at + 4 <= len(data):
            size, kind = struct.unpack_from("<HH", data, at)
            end = at + 2 + size
            if size < 2:
                break
            if kind in FUNCTION:
                inside, scopes, count = any(names.get(place) == function for place in range(at, end)), [0], 0
            elif kind in BLOCK and scopes:
                count += 1
                scopes.append(count)
            elif kind == END and scopes:
                scopes.pop()
                if not scopes and inside:
                    return sorted(found)
            elif kind in LOCAL and inside:
                text = at + LOCAL[kind]
                found.append(Local(struct.unpack_from("<i", data, at + 4)[0], data[text + 1:text + 1 + data[text]].decode("latin-1"), scopes[-1]))
            at = end
    return []


def place_of(offset: int, known: list[Local]) -> Place:
    """The local that has this dword, else a temporary."""
    below = [one for one in known if one.offset <= offset]
    if below and not (below[-1].name == "this" and offset - below[-1].offset > 3):
        own = below[-1]
        several = sum(one.name == own.name for one in known) > 1
        return Place(f"{own.name}#{own.scope}" if several else own.name, offset - own.offset)
    return Place(f"tmp{offset:+x}", 0)


class Search:
    """All choices of near and far that fit the equations but for a few."""

    def __init__(self, equations: list[Equation], deeper: list[tuple[Place, Place]]):
        """deeper: (a, b), and a is far whenever b is."""
        self.equations = equations
        self.pulls: dict[tuple[Place, bool], list[Place]] = defaultdict(list)
        for low, high in deeper:
            self.pulls[high, True].append(low)
            self.pulls[low, False].append(high)
        self.found: list[tuple[dict[Place, bool], list[int]]] = []
        self.seen: set[tuple] = set()
        self.end = 0.0

    def run(self, most: int = 4) -> int | None:
        """The least number of distances left out, or None."""
        for number in range(most + 1):
            self.end = time.time() + LIMIT
            self.choose({}, list(range(len(self.equations))), [], number)
            if self.found:
                return number
        return None

    @property
    def over(self) -> bool:
        return time.time() > self.end or len(self.found) >= ENOUGH

    def put(self, far: dict[Place, bool], place: Place, value: bool) -> dict[Place, bool] | None:
        """The choice with this place and with all that follows from it."""
        new, waiting = dict(far), [place]
        while waiting:
            one = waiting.pop()
            if one in new:
                if new[one] != value:
                    return None
                continue
            new[one] = value
            waiting += self.pulls[one, value]
        return new

    def choose(self, far: dict[Place, bool], left: list[int], out: list[int], number: int) -> None:
        if self.over:
            return
        if not left:
            key = tuple(sorted(far.items())), tuple(out)
            if key not in self.seen:
                self.seen.add(key)
                self.found.append((far, out))
            return
        first = min(left, key=lambda index: sum(place not in far for place in self.equations[index][0]))
        rest = [index for index in left if index != first]
        mentions, wanted = self.equations[first]
        self.fit(far, sorted(mentions, key=mentions.get, reverse=True), mentions, wanted, rest, out, number)
        if len(out) < number:
            self.choose(far, rest, [*out, first], number)

    def fit(self, far: dict[Place, bool], places: list[Place], mentions: dict[Place, int], wanted: int, rest: list[int], out: list[int],
            number: int) -> None:
        """Every way to have `wanted` far mentions in these places."""
        if self.over or not 0 <= wanted <= sum(mentions[place] for place in places):
            return
        if not places:
            self.choose(far, rest, out, number)
            return
        for value in ([far[places[0]]] if places[0] in far else [False, True]):
            if (new := self.put(far, places[0], value)) is not None:
                self.fit(new, places[1:], mentions, wanted - value * mentions[places[0]], rest, out, number)


def show(selector: str, form: str | None = None) -> None:
    """What 2002 says of the frame of a function, or of a form of it."""
    one = target(selector)
    copy = form is not None and one.copyable
    texts = {} if form is None else with_copies(one, [form]) if copy else in_place(one, form)
    object_ = compiled(one.unit, texts, debug=True, names=True)
    if isinstance(object_, str):
        print(object_)
        return
    functions = {function.name: function for function in shape.compiled(object_)}
    name, there = of_2002(one, [name for name in functions if f"{one.word}__1@" not in name])
    if copy:
        name = next((name for name in functions if f"{one.word}__1@" in name), name)
    ours, known = functions[name], locals_of(object_, name)
    if len(ours.calls) != len(there.calls):
        print(f"{one.title}: {len(ours.calls)} calls, and {len(there.calls)} in 2002. Only the same calls can be compared")
        return
    symbol = next(symbol for symbol in object_.symbols if symbol.name == name and symbol.section > 0)
    code = object_.sections[symbol.section - 1].data[symbol.value:symbol.value + ours.size]

    calls = [at for at, _ in ours.calls]
    room = min(there.sizes, key=lambda size: abs(size - (there.calls or (0,))[-1] - ours.size + [0, *calls][-1]))
    here, theirs = ([b - a for a, b in zip(places, places[1:])] for places in ([0, *calls, ours.size], [0, *there.calls, room]))
    mentions: list[Counter[int]] = [Counter() for _ in here]
    at = 0
    for step in DECODER.disasm(bytes(code), 0):
        while at < len(calls) and step.address >= calls[at]:
            at += 1
        mentions[at].update(operand.mem.disp for operand in step.operands if operand.type == x86.X86_OP_MEM
                            and operand.mem.base == x86.X86_REG_EBP and operand.mem.disp < 0)
    offsets = {offset: place_of(offset, known) for count in mentions for offset in count}
    now = {place: offset < -0x80 for offset, place in offsets.items()}
    names = [*(callee for _, callee in ours.calls), "the end"]

    equations, index, other = [], [], []
    for number, (mine, their) in enumerate(zip(here, theirs)):
        if (their - mine) % 3:
            other.append(f"{their - mine:+d} before {names[number]}")
            continue
        terms = Counter()
        for offset, count in mentions[number].items():
            terms[offsets[offset]] += count
        equations.append((dict(terms), sum(count for place, count in terms.items() if now[place]) + (their - mine) // 3))
        index.append(number)
    parts = defaultdict(list)
    for place in sorted(now):
        parts[place.name].append(place)
    search = Search(equations, [pair for own in parts.values() for pair in zip(own, own[1:])])
    least = search.run()

    print(f"{one.title}: {ours.size:#x} bytes, there {room:#x}; {len(calls)} calls; {sum(a != b for a, b in zip(here, theirs))} distances differ")
    if other:
        print("  no multiple of 3: " + "; ".join(other))
    if least is None:
        print("  no choice of near and far fits, also with four distances left out")
        return
    print(f"  {len(search.found)}{' or more' if search.over else ''} choices fit" + (f" with {least} distances left out" if least else ""))
    rest = defaultdict(set)
    for far, out_ in search.found:
        for number in out_:
            terms, wanted = equations[number]
            rest[index[number]].add(3 * (wanted - sum(count for place, count in terms.items() if far.get(place, now[place]))))
    for number, more in sorted(rest.items()):
        print(f"  left out before {names[number]}: then {' or '.join(f'{bytes_:+d}' for bytes_ in sorted(more))} bytes there")
    values = {place: {far.get(place, now[place]) for far, _ in search.found} for place in now}
    deep = {place: offset for offset, place in offsets.items()}
    for title, was, wanted in (("far now, near in 2002", True, {False}), ("near now, far in 2002", False, {True}),
                               ("not settled", None, {False, True})):
        places = sorted((place for place in now if values[place] == wanted and was in (None, now[place])), key=deep.get, reverse=True)
        print(f"  {title}: " + (", ".join(place.name + (f"+{place.part:x}" if place.part else "") + ("" if place.name.startswith("tmp")
                                          else f" ({bucket(place.name.partition('#')[0])})") for place in places) or "none"))
    print("  the frame of ours: " + " ".join(f"{one.name}{one.offset:+x}" for one in reversed(known) if one.offset < 0))


def run(args: argparse.Namespace) -> int:
    sys.setrecursionlimit(DEPTH)
    if not args.forms:
        for selector in args.function:
            show(selector)
        return 0
    if len(args.function) > 1:
        die("--forms: one function")
    found = forms(args.forms)
    for name in args.form or found:
        print(f"{name}: ", end="")
        show(args.function[0], found.get(name) or die(f"{args.forms}: no form {name}"))
    return 0


def options(parser: argparse.ArgumentParser) -> None:
    parser.set_defaults(run=run)
    parser.add_argument("function", nargs="+")
    parser.add_argument("--forms", type=Path, metavar="FILE")
    parser.add_argument("--form", action="append", metavar="NAME")
