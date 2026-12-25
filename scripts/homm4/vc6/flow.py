"""homm4.vc6.flow - what the passes over jumps did with the equal ends and the exits of blocks, and why.

`homm4 vc6 flow TARGET` shows for one function each equal end that was joined or left, and each exit that was copied to
the jump that goes there. Some of it depends on the frame of the function compiled before. Where it does, and our
function is not the original's, the unit is compiled once more with the other frame there.

The trace of tools/vc6/shim.c has a line for each event, its fields parted by tabs. A tuple is its address and, where it
matters, its kind, opcode and condition. Sizes are bytes of each instruction, three times: as the compiler measures them
now, with the frame by EBP, and with the frame by ESP.

    function   frame by ESP, slots by ESP, /Ot, NAME                   the passes start, twice for a function
    jumps      label, the tuple of each reference                      the ends of the blocks that jump to it are compared
    pair       A, B, equal instructions, line and own bytes of A and of B, the last jump among the equal ones,
               the unequal tuple before the end of A and of B, sizes   two of them were compared
    joined     A, B, the tuple before the end that goes, other jumps in it     A goes to the end of B
    front      label, the tuple before it, that of each reference      the pairs were left; may their end stand in front?
    both       A, B, equal instructions, their lines                   two jumps were compared for that
    placed                                                             the end stands in front of the label now
    fall       jump, equal instructions, line                          the same with the code in front of the label
    landed     jump                                                    its equal end is gone
    exit       jump, line, whether what stands in front of the block goes to it, that tuple, kinds in the block, sizes
    moved, copied                                                      the block now stands in place of the jump
    frame      flags of the body, NAME                                 the function is about to be written

The rules stand in docs/vc6/control-flow.md. The numbers in them are immediate operands all over the passes, so they are
written here, and `homm4 vc6 check` proves them.
"""
from __future__ import annotations

import argparse
from collections.abc import Callable
from dataclasses import dataclass, field

from homm4.compare import normalize
from homm4.core import coff
from homm4.sema.function import Function as Compiled
from homm4.sema.function import Index
from homm4.vc6 import il, predict, shim

LIMIT = {True: 20, False: 2}            # bytes that are cheaper as a copy than as a jump, with /Ot and without
CARRIED = 0xFFFF                        # a jump keeps the bytes of its joins in 16 bits
JUMP, RETURN, LABEL = 0x11, 0x0F, 0x1A
TABLE_JUMP, PSEUDO = 0x18B, 0x144        # opcodes; from PSEUDO on they are no instructions of the processor
ESP_FRAME, REALIGNED = 0x10, 0x600000   # flags of a body


@dataclass(frozen=True)
class Tuple:
    address: str
    kind: int
    opcode: int
    condition: int

    @property
    def leaves(self) -> bool:
        """An unconditional jump."""
        return self.kind == JUMP and self.condition == 0 and self.opcode != TABLE_JUMP


def _tuple(text: str) -> Tuple:
    address, *numbers = text.split(" ")
    return Tuple(address, *(int(number, 16) for number in numbers))


@dataclass(frozen=True)
class Sizes:
    """Bytes of the instructions of a block."""
    now: tuple[int, ...]
    ebp: tuple[int, ...]
    esp: tuple[int, ...]


def _sizes(fields: list[str]) -> Sizes:
    return Sizes(*(tuple(map(int, text.split())) for text in fields))


@dataclass
class Decision:
    """An end that is equal to another one, or an exit."""
    what: str                   # `end`, `front`, `fall` or `exit`
    line: int                   # of the jump; 0: none
    other: int                  # line of the other jump
    equal: int                  # equal instructions
    outcome: str
    bytes: tuple[int, int, int] = (0, 0, 0)     # as measured, by EBP, by ESP. 0: the size does not matter
    limit: int = 0

    @property
    def depends(self) -> bool:
        """Whether the frame of the function before decides."""
        return self.limit > 0 and (self.bytes[1] > self.limit) != (self.bytes[2] > self.limit)


@dataclass
class Function:
    name: str
    state: tuple[int, int]      # frame and slots by ESP, as the function before left them
    before: str | None          # that function
    decisions: list[Decision] = field(default_factory=list)


class Replay:
    """Works out each decision from what the compiler compared, and notes where it did something else (`VC6_FORCE` can
    make it do so). It goes on from what the compiler did."""

    def __init__(self, text: str):
        self.rows = [line.split("\t") for line in text.splitlines()]
        self.at = 0
        self.functions: list[Function] = []
        self.wrong: list[str] = []
        self.count: dict[str, int] = {}
        state, before = (0, 0), None
        while row := self.take("function") or self.take("frame"):
            name = row[-1]
            if not self.functions or self.functions[-1].name != name:
                self.functions.append(Function(name, state, before))
            if len(row) == 4:
                self.expect((int(row[0]), int(row[1])) == state, f"the frame state is {row[0]}{row[1]}, not {state}")
                self.passes(LIMIT[row[2] == "1"], row[2] == "1")
            else:
                flags = int(row[0], 16)
                by_esp = int(bool(flags & ESP_FRAME))
                state, before = (by_esp, int(by_esp or bool(flags & REALIGNED))), name
                self.tally("written")
        if self.rows[self.at:] != [["end"]]:
            raise SystemExit(f"[vc6] the trace of the jumps has an unexpected event: {self.rows[self.at]}")

    def take(self, event: str) -> list[str] | None:
        if self.rows[self.at][0] != event:
            return None
        self.at += 1
        return self.rows[self.at - 1][1:]

    def tally(self, what: str) -> None:
        self.count[what] = self.count.get(what, 0) + 1

    def expect(self, holds: bool, text: str) -> None:
        if not holds:
            self.wrong.append(f"{self.functions[-1].name}: {text}")

    def note(self, decision: Decision) -> None:
        self.functions[-1].decisions.append(decision)
        self.tally(f"{decision.what} {decision.outcome}")
        if decision.depends:
            self.tally("depends")

    def passes(self, limit: int, fast: bool) -> None:
        while True:
            if row := self.take("jumps"):
                if not self.ends(limit, fast, [_tuple(text) for text in row[1:]]):
                    self.front(row[0])
            elif row := self.take("fall"):
                self.fall(row)
            elif row := self.take("exit"):
                self.exit(limit, row)
            else:
                return

    # ---- two jumps to one label

    def ends(self, limit: int, fast: bool, references: list[Tuple]) -> bool:
        """The first jump that is left stands still, and each one behind it in the list is compared with it. A jump whose
        end was joined leaves the list; when the roles were exchanged, all start again."""
        jumps, some = [one.address for one in references if one.leaves], False
        self.pseudo = {one.address for one in references if not 0 < one.opcode < PSEUDO}
        own = {jump: (0, 0, 0) for jump in jumps}
        while jumps:
            still, tried = jumps[0], {jumps[0]}
            while others := [jump for jump in jumps if jump not in tried]:
                jump = others[0]
                tried.add(jump)
                outcome = self.pair(limit, fast, jump, still, own)
                some = some or outcome in ("joined", "exchanged")
                gone = {"joined": {jump}, "exchanged": {still}}.get(outcome, set()) | self.gone
                jumps = [one for one in jumps if one not in gone]
                if outcome == "exchanged":
                    break
            else:
                jumps.remove(still)
        return some

    def pair(self, limit: int, fast: bool, a: str, b: str, own: dict[str, tuple[int, int, int]]) -> str:
        self.gone = set()
        if a in self.pseudo or b in self.pseudo:
            return "different"
        row = self.take("pair")
        if row is None or row[:2] != [a, b]:
            raise SystemExit(f"[vc6] {self.functions[-1].name}: the jumps {a} and {b} are due, the trace has {self.rows[self.at]}")
        equal, line, other, own_a, own_b = map(int, row[2:7])
        inner, end_a, end_b, sizes = row[7], _tuple(row[8]), _tuple(row[9]), _sizes(row[10:13])
        self.expect((own_a, own_b) == (own[a][0], own[b][0]), f"the jumps of lines {line} and {other} carry {own_a} and {own_b} bytes")
        decision = Decision("end", line, other, equal, "different")
        goes, start = None, end_a.address
        if equal and (not fast or end_a.leaves or end_a.kind == RETURN):
            goes = "joined"
        elif equal and (end_b.leaves or end_b.kind == RETURN):
            goes, start = "exchanged", end_b.address
        elif equal:
            decision.limit = limit
            decision.bytes = tuple(_until(size, limit - 1) + max(own[a][i], own[b][i])
                                   for i, size in enumerate((sizes.now, sizes.ebp, sizes.esp)))
            if decision.bytes[0] > limit:
                goes = "joined"
            elif inner != "0":
                goes, start = "joined", inner
            if self.rows[self.at][0] == "joined":
                own[b] = tuple(max(limit, size + mine) & CARRIED for size, mine in zip(decision.bytes, own[b]))
        done = self.take("joined")
        if equal:
            decision.outcome = "joined" if done else "too small"
        self.note(decision)
        if done:
            self.gone = set(done.pop().split())
        due = None if goes is None else [b, a, start] if goes == "exchanged" else [a, b, start]
        self.expect(done == due, f"the ends of lines {line} and {other}: {done or 'nothing'} instead of {due or 'nothing'}")
        return (goes or "joined") if done else decision.outcome

    def front(self, label: str) -> None:
        """When no code falls into the label, an equal end of any size can stand in front of it, for no jump."""
        row = self.take("front")
        self.expect(row is not None and row[0] == label, "ends are not looked at again")
        if row is None:
            return
        before, references = _tuple(row[1]), [_tuple(text) for text in row[2:]]
        jumps = [one for one in references if one.leaves]
        if not before.leaves and before.kind != RETURN:
            return
        for i, a in enumerate(jumps):
            for b in jumps[i + 1:]:
                if not (0 < a.opcode < PSEUDO and 0 < b.opcode < PSEUDO):
                    continue
                pair = self.take("both")
                if pair is None or pair[:2] != [a.address, b.address]:
                    raise SystemExit(f"[vc6] {self.functions[-1].name}: the jumps {a} and {b} are due, the trace has {self.rows[self.at]}")
                equal, line, other = map(int, pair[2:])
                self.note(Decision("front", line, other, equal, "joined" if equal else "different"))
                done = self.take("placed") is not None
                self.expect(done == bool(equal), f"the ends of lines {line} and {other}, equal in {equal}: {done}")
                if done:
                    return

    # ---- a jump and the code in front of its label

    def fall(self, row: list[str]) -> None:
        equal, line = int(row[1]), int(row[2])
        self.note(Decision("fall", line, 0, equal, "joined" if equal else "different"))
        done = self.take("landed")
        self.expect(done == ([row[0]] if equal else None), f"the end of line {line}, equal to the code in front of its label: {done}")

    # ---- the block that a jump goes to

    def exit(self, limit: int, row: list[str]) -> None:
        line, enters, before = int(row[1]), row[2] == "1", _tuple(row[3])
        kinds, sizes = [int(kind, 16) for kind in row[4].split()], _sizes(row[5:8])
        decision = Decision("exit", line, 0, 0, "left")
        if before.leaves and not enters and LABEL not in kinds:
            decision.outcome = "moved"
        else:
            decision.limit = limit
            decision.bytes = (sum(sizes.now), sum(sizes.ebp), sum(sizes.esp))
            if decision.bytes[0] <= limit:
                decision.outcome = "copied"
        done = "moved" if self.take("moved") is not None else "copied" if self.take("copied") is not None else "left"
        self.expect(done == decision.outcome, f"the exit behind line {line} is {done}, not {decision.outcome}")
        decision.outcome = done
        self.note(decision)


def _until(sizes: tuple[int, ...], enough: int) -> int:
    """The sum, up to the instruction with which it is larger than `enough`."""
    total = 0
    for size in sizes:
        total += size
        if total > enough:
            break
    return total


def of(unit: str) -> Replay:
    return Replay((shim.capture(unit) / "flow.txt").read_text("latin-1"))


# ---------------------------------------------------------------- the command
FRAMES = {(0, 0): "by EBP or none", (1, 1): "by ESP", (0, 1): "by EBP, with an aligned stack"}


def _text(one: Decision, line: Callable[[int], str]) -> str:
    if one.what == "exit":
        size = f"block of {one.bytes[0]} bytes" if one.limit else "block"
        what = f"jump of {line(one.line)}: the {size} that it goes to " + {
            "copied": "is copied to it", "moved": "moves to it", "left": "stays: more than the limit"}[one.outcome]
    else:
        where = {"fall": "the code in front of its label", "end": f"the jump of {line(one.other)}",
                 "front": f"the jump of {line(one.other)}"}[one.what]
        what = (f"jump of {line(one.line)}: {one.equal} equal instruction{'s' * (one.equal > 1)} in front of it and of {where}, "
                + (f"{one.bytes[0]} bytes with what was joined before, " if one.limit else "")
                + {"joined": "joined", "too small": "left: not more than the limit"}[one.outcome])
    if one.depends:
        what += f"    <-- {one.bytes[1]} bytes after a frame by EBP, {one.bytes[2]} after one by ESP"
    return what


def same(ours: normalize.Ours, theirs: normalize.Theirs) -> bool:
    """The same bytes, with references at the same places."""
    mine, retail = bytearray(ours.data), bytearray(theirs.data)
    for data, fixups in ((mine, ours.fixups), (retail, theirs.fixups)):
        for fixup in fixups:
            data[fixup[0]:fixup[0] + 4] = bytes(4)
    return mine == retail and [one[0] for one in ours.fixups] == [one[0] for one in theirs.fixups]


def with_other_frame(unit: str, name: str) -> normalize.Ours:
    """The function, compiled as if the one before it had the other kind of frame."""
    data = shim.compile_with(unit, shim.UNITS / unit / "other.obj", VC6_FLOW="other.txt", VC6_OTHER=name)
    return next(one for one in normalize.Ourselves(coff.Coff.parse(data, unit)).functions if one.symbol.name == name)


@dataclass
class Pair:
    """A function in ours and in the original."""
    unit: str
    name: str                               # with decoration, as our object has it
    title: str
    score: float | None
    ours: normalize.Ours
    theirs: normalize.Theirs


def pair(target: str) -> Pair:
    compiled = Compiled(Index(), target, True)
    if not compiled.compiled:
        raise SystemExit(f"[vc6] {compiled.name} [{compiled.unit}] has no source")
    sides = normalize.of(compiled.unit, compiled.index.image)
    if compiled.rva not in sides.pairs:
        raise SystemExit(f"[vc6] the object of {compiled.unit} has no {compiled.name}")
    ours, theirs = sides.pairs[compiled.rva], sides.theirs[compiled.rva]
    name = ours.symbol.name
    return Pair(compiled.unit, name, f"{predict.readable({name})[name]} [{compiled.unit}]", compiled.score, ours, theirs)


def first_line(stream: il.Unit, name: str) -> int:
    """The source line that the trace counts from."""
    body = next((one for one in stream.bodies if one.name and name in (one.name, "_" + one.name, "@" + one.name)), None)
    if body is None:
        raise SystemExit(f"[vc6] the first pass wrote no {name}")
    return stream.lines(body)[0][1]


def run(args: argparse.Namespace) -> int:
    two = pair(args.target)
    replay, name = of(two.unit), two.name
    first = first_line(il.of(two.unit), name)
    found = next((one for one in replay.functions if one.name == name), None)
    if found is None:
        raise SystemExit(f"[vc6] the trace of {two.unit} has no {name}")
    print(f"[{two.title} {two.score}%: compiled after "
          f"{predict.readable({found.before})[found.before] + ', frame ' + FRAMES[found.state] if found.before else 'nothing: it is the first'}]")
    shown = dict.fromkeys(_text(one, lambda line: f"line {first + line - 1}" if line else "no line")
                          for one in found.decisions if one.outcome != "different")
    print("\n".join(f"  {text}" for text in shown) or "  no equal ends, no exits")
    agrees, depends = same(two.ours, two.theirs), any(one.depends for one in found.decisions)
    if depends and not agrees:
        other = same(with_other_frame(two.unit, name), two.theirs)
        print("After a function with the other kind of frame it "
              + ("is the original's code: look for what the original compiled before it." if other else
                 "is not the original's code either."))
    elif depends:
        print("Its code depends on the frame of the function before it, and is the original's.")
    return 0
