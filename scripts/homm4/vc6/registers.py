"""homm4.vc6.registers - the first value of a function that has another register or place than in the original, and why.

The instructions of the two functions are paired by their form: operation, sizes and kinds of the operands. Each register
in ours belongs to a value, by the trace of homm4.vc6.allocation, and the paired instruction shows where the original has
this value. The compiler decides in this order, and each decision only knows those before it:

    operands      which of the two operands of an operation is evaluated first, by rank
    groups        values that live over more than one statement, by priority
    temporaries   values inside of one statement, in the order of the code
    taken out     values of memory that get a register of their own because the processor likes it, block by block from the end
    frame         places of the values that have no register

So the first difference in this order is the one to look at. Operands are named only where a hash decides about them.
docs/vc6/registers.md has the rules.
"""
from __future__ import annotations

import argparse
import re
from collections import Counter, defaultdict
from dataclasses import dataclass
from difflib import SequenceMatcher
from functools import cached_property
from itertools import takewhile

import capstone
from capstone import x86

from homm4.vc6 import allocation, flow, il
from homm4.vc6.allocation import BYTE, NAMES, Choice, Function, Operand, Request, Split, Value
from homm4.vc6.predict import readable

WHOLE = {name: number for number, names in {1: "eax ax al ah", 2: "ecx cx cl ch", 3: "edx dx dl dh", 4: "ebx bx bl bh",
                                            5: "esp sp", 6: "ebp bp", 7: "esi si", 8: "edi di"}.items() for name in names.split()}
SAVED = {4, 6, 7, 8}                    # registers that a function gives back as it found them
AGREE = "Registers and places in the frame agree."
FEW = 33                                # an edit of the source adds or removes fewer expressions than this
ARGUMENTS = 8                           # place of the first parameter; the places of locals are below 0


@dataclass(frozen=True)
class Part:
    """A register, or a place in the frame, in an instruction."""
    frame: bool
    value: int


@dataclass
class Instruction:
    offset: int
    text: str
    form: str
    parts: list[Part]


def instructions(data: bytes, fixups: list) -> list[Instruction]:
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    decoder.detail = True
    # A word with a fixup is an operand, never the start of an instruction: there the tables of the switches begin.
    bound = {fixup[0] for fixup in fixups}
    decoded = list(takewhile(lambda one: one.address not in bound, decoder.disasm(data, 0)))
    frames = {"esp", "ebp"} if any(one.mnemonic == "mov" and one.op_str == "ebp, esp" for one in decoded[:12]) else {"esp"}
    return [_instruction(one, frames, not bound.isdisjoint(range(one.address, one.address + one.size))) for one in decoded]


def _instruction(one: capstone.CsInsn, frames: set[str], refers: bool) -> Instruction:
    form, parts = [one.mnemonic], []
    grows = one.op_str.startswith("esp, ")
    for operand in one.operands:
        if operand.type == x86.X86_OP_REG:
            name = one.reg_name(operand.reg)
            form.append(f"r{operand.size}" if name in WHOLE else name)
            if name in WHOLE:
                parts.append(Part(False, WHOLE[name]))
        elif operand.type == x86.X86_OP_MEM:
            base, index = (one.reg_name(number) if number else "" for number in (operand.mem.base, operand.mem.index))
            frame = base in frames
            form.append(f"m{operand.size}{'f' if frame else 'b' * bool(base)}{index and f'i{operand.mem.scale}'}"
                        + ("" if frame or refers else f"{operand.mem.disp:+}"))
            parts += [Part(False, WHOLE[name]) for name in (base, index) if name in WHOLE and name not in frames]
            if frame:
                parts.append(Part(True, operand.mem.disp))
        else:
            form.append("=" if refers or grows or one.mnemonic[0] == "j" else f"={operand.imm}")
    return Instruction(one.address, f"{one.mnemonic} {one.op_str}".strip(), " ".join(form), parts)


def growth(code: list[Instruction]) -> int:
    """Bytes of the frame below the return address, as far as the code shows it: values and saved registers."""
    size = next((int(found[1], 0) for one in code if (found := re.fullmatch(r"sub esp, (\w+)", one.text))), 0)
    return size + 4 * len({one.text for one in code if re.fullmatch(r"pop e(bx|bp|si|di)", one.text)})


class Page:
    """What the command shows for one function."""

    def __init__(self, one: Function, ours: list[Instruction], theirs: list[Instruction], first_line: int):
        self.one, self.ours, self.theirs, self.first_line = one, ours, theirs, first_line
        self.rows = {offset: (line, [text.split() for text in operands]) for offset, line, _, operands in one.code}
        self.by_symbol = defaultdict(list)
        for found in one.choices:
            self.by_symbol[found.variable.symbol].append(found)
        for found in (*one.requests, *one.splits):
            self.by_symbol[found.symbol].append(found)
        self.values = {value.variable.symbol: value for value in one.values}
        matcher = SequenceMatcher(None, [one.form for one in ours], [one.form for one in theirs], autojunk=False)
        self.blocks = matcher.get_opcodes()
        self.pairs = [(ours[i1 + at], theirs[j1 + at]) for what, i1, i2, j1, j2 in self.blocks if what == "equal"
                      for at in range(i2 - i1)]
        self.there: dict[int, Counter] = defaultdict(Counter)       # id of a decision -> registers in the original
        self.shift: dict[str, Counter] = defaultdict(Counter)       # symbol of a value in the frame -> how far it moved
        self.first: dict[int, Instruction] = {}                     # id of a decision -> an instruction that shows it
        for mine, other in self.pairs:
            for part, original in zip(mine.parts, other.parts):
                if part.frame:
                    for fields in self.fields(mine, "s"):
                        self.shift[fields[3]][original.value - part.value] += 1
                    continue
                for decision in self.decisions(mine, part.value):
                    self.there[id(decision)][original.value] += 1
                    if original.value != part.value:
                        self.first.setdefault(id(decision), mine)

    def fields(self, mine: Instruction, kind: str) -> list[list[str]]:
        return [fields for fields in self.rows.get(mine.offset, (0, []))[1] if fields[1] == kind]

    def decisions(self, mine: Instruction, register: int) -> list[Choice | Request | Split]:
        """Those that put a value into this register here."""
        symbols = {fields[3] for fields in self.fields(mine, "r") if int(fields[2]) == register}
        return [found for symbol in symbols for found in self.by_symbol.get(symbol, []) if found.register == register]

    def original(self, decision: Choice | Request | Split) -> int | None:
        """The register of the value in the original."""
        votes = self.there.get(id(decision))
        return votes.most_common(1)[0][0] if votes else None

    def differs(self, decision: Choice | Request | Split) -> bool:
        return self.original(decision) not in (None, decision.register)

    # ---- words

    def line(self, line: int) -> str:
        return f"line {self.first_line + line - 1}" if line else "no line"

    @cached_property
    def shown(self) -> dict[tuple[str, int | None], tuple[int, str]]:
        """Line and text of an instruction for each value and register, one that sets it if there is one."""
        sets, reads = {}, {}
        for one in self.ours:
            line, operands = self.rows.get(one.offset, (0, []))
            for side, kind, number, symbol in operands:
                key = symbol, int(number) if kind == "r" else None
                (sets if side == "D" else reads).setdefault(key, (line, one.text))
        return reads | sets

    def name(self, symbol: str, register: int | None, variable: allocation.Variable | None = None) -> str:
        if variable and variable.kind == allocation.CONSTANT:
            return f"the constant {variable.name or 'address'}"
        if variable and variable.name and not variable.name.startswith("_$"):
            return f"`{variable.name}`" + (" (parameter)" if variable.kind == allocation.PARAMETER else "")
        if (symbol, register) not in self.shown:
            return "a value that the code no longer has"
        line, text = self.shown[symbol, register]
        return f"the value of `{text}`, {self.line(line)}"

    def title(self, choice: Choice) -> str:
        return self.name(choice.variable.symbol, choice.register, choice.variable)

    def weight(self, choice: Choice) -> str:
        """The priority and the blocks that make it."""
        number = choice.group.number
        if (blocks := self.one.blocks.get(number)) is None or sum(f * r for f, r, _ in blocks) != choice.priority:
            return f"priority {choice.priority}"
        used = sorted((one for one in blocks if one[1] > 0), key=lambda one: -one[0] * one[1])
        idle = -sum(factor * references for factor, references, _ in blocks if references < 0)
        terms = [f"{references} x {factor} from {self.line(line)}" for factor, references, line in used[:4]]
        return (f"priority {choice.priority}: " + ", ".join(terms) + (f", {len(used) - 4} blocks more" if len(used) > 4 else "")
                + (f", less {idle} for blocks without it" if idle else ""))

    # ---- reasons

    def why(self, choice: Choice) -> list[str]:
        ours, theirs = choice.register, self.original(choice)
        if theirs not in choice.group.left:
            return self.why_not(choice, theirs)
        costs, lines = choice.costs, []
        if costs[theirs] > costs[ours]:
            lines.append(f"{NAMES[theirs]} was free, but dearer: {costs[theirs]} against {costs[ours]}")
            for number, count in choice.group.copies:
                if number == ours:
                    lines.append(f"  {NAMES[ours]} saves {count}: the value is copied to or from it")
            for other in choice.near:
                if other.weight > 0 and theirs in other.left:
                    copies = sum(count for number, count in other.copies if number == theirs)
                    if copies or len(other.left) == 1:
                        lines.append(f"  {NAMES[theirs]} " + (f"would save {copies} for" if copies else "is the last one left for")
                                     + f" {self.other(other.number)}")
            return lines
        lines.append(f"{NAMES[theirs]} was free and costs the same: the first in the order "
                     f"{' '.join(NAMES[one] for one in self.order)} is taken")
        holders = [one for other in choice.near if (one := self.choice(other.number)) and self.original(one) == ours]
        for one in holders[:3]:
            lines.append(f"  in the original {NAMES[ours]} has {self.title(one)}: there it came first. In ours it has {self.weight(one)}")
            if one.priority == choice.priority:
                lines.append("    the same priority: " + ("the one that is set in a later block comes first" if one.place != choice.place else
                             "both are set in one block, and the one that the compiler met later comes first"))
        if not holders:
            lines.append(f"  something of the original has {NAMES[ours]} while this value lives: a value that ours has not, or "
                         "one whose life ends before in ours" + (", or a call" if ours not in SAVED else ""))
        return lines

    def why_not(self, choice: Choice, register: int) -> list[str]:
        """Why the group could not have the register."""
        number, name = choice.group.number, NAMES[register]
        for earlier in self.one.choices[:self.one.choices.index(choice)]:
            if earlier.register == register and any(other.number == number for other in earlier.near):
                there = self.original(earlier)
                return [f"{name} was taken: {self.title(earlier)} came first, {self.weight(earlier)}",
                        "  in the original it has " + ("the same register: there the two do not live at the same time" if there == register
                                                       else NAMES[there] if there else "no place that the paired code shows")]
        if number in self.one.kept and register in BYTE:
            return [f"{name} was not possible: {self.line(self.one.kept[number])} needs the last byte register for another value"]
        return [f"{name} was not possible: a call" * (register not in SAVED) + f"{name} was not possible: an instruction" * (register in SAVED)
                + " in the life of the value uses it, or its size does not fit. In the original it lives elsewhere, or is another value"]

    def choice(self, number: int) -> Choice | None:
        return next((one for one in self.one.choices if one.group.number == number), None)

    def other(self, number: int) -> str:
        found = self.choice(number)
        return self.title(found) if found else "a value that got no register"

    def why_temporary(self, request: Request) -> list[str]:
        ours, theirs = request.register, self.original(request)
        if ours == request.wanted:
            return [f"{NAMES[ours]} is where the value goes next, and it was free"]
        if theirs == request.wanted:
            return [f"{NAMES[theirs]} is where the value goes next, but it was not free"]
        scratch = self.order[:3]
        if ours not in scratch or theirs not in scratch:
            return [f"in use {_names(request.used)}, not possible {_names(request.barred)}: the first free one in the order "
                    f"{' '.join(NAMES[one] for one in self.order)}"]
        turn = scratch[request.cursor:] + scratch[:request.cursor]
        lines = [f"EAX, ECX and EDX go in turn, and it was the turn of {NAMES[turn[0]]}"
                 + (f"; not free: {_names(request.used + request.barred)}" if ours != turn[0] else "")]
        steps = (scratch.index(theirs) - scratch.index(ours)) % 3
        before = [one for one in self.one.requests[:self.one.requests.index(request)] if self.original(one) == one.register]
        since = f" since {self.name(before[-1].symbol, before[-1].register)}" if before else ""
        lines.append(f"  the original is {steps} further: {steps} more or {3 - steps} fewer such values{since}. A getter that "
                     "is copied in place uses EAX and takes no turn")
        return lines

    def why_split(self, split: Split) -> list[str]:
        ours, theirs = split.register, self.original(split)
        if theirs in split.busy:
            return [f"{NAMES[theirs]} was in use there"]
        if theirs not in split.used and ours in split.used:
            return [f"the function had not used {NAMES[theirs]} so far, looking from its end: those in use go first, in turn"]
        return ["the registers that the function has used so far go in turn, from the end of each block: one such value more "
                "or fewer behind it in the block"]

    # ---- the frame

    @cached_property
    def homes(self) -> dict[str, tuple[int, int]]:
        """The place of each value, here and in the original."""
        here = {fields[3]: int(fields[2]) for _, operands in self.rows.values() for fields in operands if fields[1] == "s"}
        fixed = Counter()
        for symbol, votes in self.shift.items():
            if here.get(symbol, 0) >= ARGUMENTS:
                fixed.update(votes)
        base = fixed.most_common(1)[0][0] if fixed else growth(self.theirs) - growth(self.ours) if self.one.by_esp else 0
        return {symbol: (here[symbol], here[symbol] + votes.most_common(1)[0][0] - base)
                for symbol, votes in self.shift.items() if symbol in here}

    def why_place(self, value: Value) -> list[str]:
        here, there = self.homes[value.variable.symbol]
        votes, bin = self.shift[value.variable.symbol], self.bin(value)
        lines = [f"at {here}, in the original at {there}{_share(votes)}"]
        for one in self.one.values:
            mine, other = self.homes.get(one.variable.symbol, (None, None))
            if len(votes) > 1 or one is value:
                continue
            if one.number in bin.values and other not in (None, there):
                lines.append(f"  {self.place(one)} has the same place, not so in the original: there the two live at the same time")
            elif one.number not in bin.values and other == there != mine:
                lines.append(f"  the original has {self.place(one)} in the same place: there the two do not live at the same time")
        large = sum(one.bytes for one in self.one.bins) > allocation.SORTED_FROM
        lines.append(f"  a frame of more than {allocation.SORTED_FROM} bytes goes by references for each byte, the most next to the "
                     "register; for equal ones the compiler's sort keeps no order" if large else
                     "  the frame goes by size, the smallest next to the register, then by references, the most first; of equal ones, "
                     "that comes first whose last reference stands first")
        lines.append(f"  its place: {self.sizes(bin)}")
        if lies := next((one for one in self.one.values if self.homes.get(one.variable.symbol, (None,))[0] == there), None):
            lines.append(f"  at {there} ours has {self.name(lies.variable.symbol, None, lies.variable)}: {self.sizes(self.bin(lies))}")
        return lines

    def bin(self, value: Value) -> allocation.Bin:
        return next(bin for bin in self.one.bins if value.number in bin.values)

    @staticmethod
    def sizes(one: Value | allocation.Bin) -> str:
        return f"{one.bytes} bytes, {one.references} references"

    def place(self, value: Value) -> str:
        return f"{self.name(value.variable.symbol, None, value.variable)} ({self.sizes(value)})"

    # ---- the page

    def moved(self) -> list[Value]:
        """Values with another place, in the order in which the places are given."""
        bins = self.one.bins[::-1] if self.one.by_esp else self.one.bins
        values = {value.number: value for value in self.one.values}
        return [value for bin in bins for value in map(values.get, sorted(bin.values))
                if len(set(self.homes.get(value.variable.symbol, (0,)))) > 1]

    def ties(self, line: int) -> list[str]:
        """The operations of a line whose operands have only the hash to go by, if the source can turn them round."""
        found = {}
        for one in self.one.pairs:
            first, second = sorted((one.first, one.second), key=lambda side: -side.rank)
            if one.line == line and first.rank >> 16 == second.rank >> 16 and first.rank != second.rank \
                    and all(side.name if side.what in ("v", "c") else side.what in ("e", "l") for side in (first, second)):
                found[first, second] = {first.what, second.what}
        names = readable({side.name for pair in found for side in pair if side.what == "c"})
        lines = []
        for (first, second), kinds in found.items():
            if kinds == {"v"}:
                why = "a variable gets its number where the function mentions it first"
            elif "c" in kinds:
                why = f"a function gets its number from the headers in front. The other order needs {_turn(first, second, 'symbol')}"
            elif turn := _turn(first, second, "expression", FEW):
                why = f"each distinct expression of a function gets the next number, in the order of the code. The other order needs {turn} in front"
            else:
                continue
            lines += [f"  {_operand(first, names)} is evaluated before {_operand(second, names)}: "
                      "they cost the same, and the larger hash goes first", f"    {why}"]
        return lines

    def lines(self, order: tuple[int, ...]) -> list[str]:
        self.order = order
        lines = []
        for what, i1, i2, j1, j2 in self.blocks:
            if what != "equal":
                mine, other = self.ours[i1:i2], self.theirs[j1:j2]
                line = self.rows.get(mine[0].offset if mine else self.ours[max(i1 - 1, 0)].offset, (0, []))[0]
                more = sum(one[0] != "equal" for one in self.blocks) - 1
                lines += [f"The code first has another form at {self.line(line)}" + (f", and at {more} other place{'s' * (more > 1)}" if more else "") + ":",
                          "  ours      " + ("; ".join(one.text for one in mine[:4]) or "nothing"),
                          "  original  " + ("; ".join(one.text for one in other[:4]) or "nothing"), *self.ties(line)]
                break
        for title, found, why in (("group", self.one.choices, self.why), ("temporary", self.one.requests, self.why_temporary),
                                  ("value taken out", self.one.splits, self.why_split)):
            if wrong := [one for one in found if self.differs(one)]:
                first = wrong[0]
                choice = isinstance(first, Choice)
                lines.append(f"The first {title} with another register is number {found.index(first) + 1} of {len(found)}; "
                             f"{len(wrong)} of them differ{'s' * (len(wrong) == 1)}:")
                lines.append(f"  {self.title(first) if choice else self.name(first.symbol, first.register)}: {NAMES[first.register]}, "
                             f"in the original {NAMES[self.original(first)]}{_share(self.there[id(first)])}")
                if choice:
                    lines.append(f"  {self.weight(first)}")
                return lines + [f"  {text}" for text in why(first)]
        if wrong := self.moved():
            lines.append(f"The registers agree. The first value with another place in the frame, of {len(wrong)}:")
            lines.append(f"  {self.name(wrong[0].variable.symbol, None, wrong[0].variable)}")
            return lines + [f"  {text}" for text in self.why_place(wrong[0])]
        odd = [(mine, other) for mine, other in self.pairs
               if [part.value for part in mine.parts if not part.frame] != [part.value for part in other.parts if not part.frame]]
        if odd:
            mine, other = odd[0]
            line = self.rows.get(mine.offset, (0,))[0]
            lines.append(f"No value has another register, but {len(odd)} instruction{'s use' if len(odd) > 1 else ' uses'} others, "
                         f"the first at {self.line(line)}:")
            lines += [f"  ours      {mine.text}", f"  original  {other.text}"]
            return lines + [one for one in self.ties(line) if one not in lines]
        return lines + [AGREE[:-1] + " where the code has the same form." if lines else AGREE]


def _operand(side: Operand, names: dict[str, str]) -> str:
    what = {"e": "the value of an expression", "l": "a load through the value of an expression"}.get(side.what)
    return f"{what or '`' + names.get(side.name, side.name) + '`'} (number {side.number:,})"


def _turn(first: Operand, second: Operand, what: str, most: int = 0x10000) -> str:
    """How many symbols of their kind more or fewer in front of two operands turn them round."""
    def turned(more: int) -> bool:
        return first.hash(more) < second.hash(more)

    found = []
    for sign, word in ((1, "more"), (-1, "fewer")):
        end = most if sign > 0 else min(most, *(side.number for side in (first, second) if side.what != "v"), 0x10000)
        if near := next((count for count in range(1, end) if turned(sign * count)), 0):
            far = next((count for count in range(near, end) if not turned(sign * count)), end) - 1
            found.append((f"{near:,} to {far:,}" if near < far else f"{near:,}") + f" {what}{'s' * (far > 1)} {word}")
    return " or ".join(found)


def _share(votes: Counter) -> str:
    """How many of the instructions say so, when they do not agree."""
    most, total = votes.most_common(1)[0][1], sum(votes.values())
    return f" ({most} of {total} instructions; at the others the original has another value)" if most < total else ""


def _names(registers: tuple[int, ...]) -> str:
    return " ".join(NAMES[one] for one in sorted(set(registers))) or "none"


def run(args: argparse.Namespace) -> int:
    pair = flow.pair(args.target)
    replay, stream = allocation.of(pair.unit), il.of(pair.unit)
    one = next((one for one in replay.functions if one.name == pair.name), None)
    if one is None:
        raise SystemExit(f"[vc6] the trace of {pair.unit} has no {pair.name}")
    ours, theirs = (instructions(side.data, side.fixups) for side in (pair.ours, pair.theirs))
    page = Page(one, ours, theirs, flow.first_line(stream, pair.name))
    lines = page.lines(replay.order)
    print(f"[{pair.title} {pair.score}%: {len(page.pairs)} of {len(theirs)} instructions have the same form; {len(one.choices)} groups, "
          f"{len(one.requests)} temporaries, {len(one.splits)} values taken out, {len(one.values)} values in {len(one.bins)} places of the frame]")
    calls = [sum(one.text.startswith("call") for one in side) for side in (ours, theirs)]
    if calls[0] != calls[1]:
        print(f"{calls[0]} calls, {calls[1]} in the original: begin with `homm4 vc6 predict-inline`.")
    agrees = flow.same(pair.ours, pair.theirs)
    if lines == [AGREE] and not agrees:
        lines.append(f"What differs is no instruction: a table, a reference, or the length, {len(pair.ours.data)} bytes "
                     f"and {len(pair.theirs.data)} in the original.")
    print("\n".join(lines))
    return int(not agrees)
