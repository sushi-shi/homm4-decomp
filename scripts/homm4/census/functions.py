"""homm4.census.functions - where every function of .text starts and ends.

Complete was linked from objects that hold one section for each function, on
16-byte boundaries, with 0x90 between them; only the C runtime packs several
functions into one section. The census walks .text from its first byte. At
each start it follows the code (branches, switch tables, catch blocks) and
takes the end of what it reached as the function's end; behind the padding
stands the next start. Two things need to be known beforehand, so the walk is
repeated until they no longer change: the starts that calls, tables and
pushed addresses name.

    code     [start, end of code)    a jump out of it is a tail call
    tables   [end of code, end)      switch tables: 4-byte targets, 1-byte indices

The unwind funclets and registration stubs of C++ exceptions stand in one band
at the end of .text. They are read from the FuncInfo records (homm4.census.eh).
"""
from __future__ import annotations

import heapq
import struct
from bisect import bisect_right
from dataclasses import dataclass, field

import capstone
from capstone import x86

from homm4.census import eh, libraries
from homm4.core.pe import Pe

PADDING = (0x90, 0xCC)
HANDLER = "__except_handler3"           # of a function with __try; the scope table is pushed in front of it
MOV_EAX = 0xB8
ENDS = {"ret", "retf", "iretd", "int3", "hlt", "ud2"}


@dataclass(slots=True)
class Instruction:
    size: int
    flow: str                           # next, call, jump, branch, end
    target: int | None = None           # of a direct call, jump or branch
    bound: int | None = None            # `cmp register, bound`
    switch: int | None = None           # `jmp [index * 4 + switch]`
    index: int | None = None            # a byte read at [register + index], inside .text
    code: tuple[int, ...] = ()          # addresses inside .text given as immediates
    fields: tuple[tuple[int, int, bool], ...] = ()   # (offset, value, immediate) of 4-byte operands


@dataclass
class Body:
    start: int
    end: int = 0                        # of the code
    tables: list[tuple[int, int, str]] = field(default_factory=list)   # rva, size, jump or byte
    sites: set[int] = field(default_factory=set)                       # instructions reached
    calls: set[int] = field(default_factory=set)
    tails: set[int] = field(default_factory=set)
    pushed: set[int] = field(default_factory=set)
    blocks: set[int] = field(default_factory=set)                      # its blocks of __finally, which it calls
    stub: int = 0                                                      # its exception handler
    skipped: list[tuple[int, int]] = field(default_factory=list)       # code nothing reaches

    @property
    def last(self) -> int:
        return max([self.end, *(rva + size for rva, size, _ in self.tables)])


class Code:
    """The instructions of .text, decoded once on demand."""

    def __init__(self, image: Pe):
        self.image = image
        self.low, self.high = image.text.rva, image.text.end
        self.data = image.read(self.low, image.text.size)
        self.decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.decoder.detail = True
        self.known: dict[int, Instruction | None] = {}

    def __getitem__(self, rva: int) -> Instruction | None:
        if rva not in self.known:
            self.known[rva] = self.decode(rva)
        return self.known[rva]

    def byte(self, rva: int) -> int:
        return self.data[rva - self.low]

    def dword(self, rva: int) -> int:
        return struct.unpack_from("<I", self.data, rva - self.low)[0]

    def inside(self, address: int) -> int | None:
        """The RVA of an address, when it is one of .text."""
        rva = address - self.image.base
        return rva if self.low <= rva < self.high else None

    def decode(self, rva: int) -> Instruction | None:
        at, base = rva - self.low, self.image.base
        found = next(self.decoder.disasm(self.data[at:at + 16], base + rva, 1), None)
        if found is None:
            return None
        name, operands = found.mnemonic, found.operands
        result = Instruction(found.size, "next")
        if name in ENDS:
            result.flow = "end"
        elif name == "call":
            result.flow = "call"
        elif name == "jmp":
            result.flow = "jump"
        elif name[0] == "j" or name.startswith("loop"):
            result.flow = "branch"
        if result.flow != "next" and operands and operands[0].type == x86.X86_OP_IMM:
            if result.flow != "end":
                result.target = (operands[0].imm & 0xFFFFFFFF) - base
            return result
        fields, code = [], []
        for operand in operands:
            if operand.type == x86.X86_OP_IMM and found.imm_size == 4:
                value = operand.imm & 0xFFFFFFFF
                if self.image.base <= value < self.image.base + self.image.end:
                    fields.append((found.imm_offset, value, True))
                    if (target := self.inside(value)) is not None:
                        code.append(target)
            elif operand.type == x86.X86_OP_MEM and found.disp_size == 4:
                value = operand.mem.disp & 0xFFFFFFFF
                if self.image.base <= value < self.image.base + self.image.end:
                    fields.append((found.disp_offset, value, False))
                    target = self.inside(value)
                    if target is not None and result.flow == "jump" and operand.mem.scale == 4:
                        result.switch = target
                    elif target is not None and operand.size == 1 and operand.mem.base:
                        result.index = target
        if name == "cmp" and operands[1].type == x86.X86_OP_IMM:
            result.bound = operands[1].imm & 0xFFFFFFFF
        result.fields, result.code = tuple(fields), tuple(code)
        return result


class Census:
    def __init__(self, image: Pe):
        self.image = image
        self.code = Code(image)
        self.eh = eh.Band(image)
        self.data = pointers(self.code, self.eh.start)
        self.starts: dict[int, str] = {image.entry: "entry"}
        for rva in self.data:
            self.starts.setdefault(rva, "data")
        self.library = {found.rva: found for found in libraries.find(image, image.text.rva, self.eh.start)}
        self.starts |= {rva: "library" for rva in self.library}
        self.fixed = sorted(self.library)
        self.handlers = {found.rva for found in self.library.values() if found.name == HANDLER}
        self.bodies: list[Body] = []
        self.funclets: list[Body | None] = []
        self.order: list[int] = []          # the starts that code names
        self.unread: list[tuple[int, int]] = []

    def run(self) -> Census:
        band = sorted([*self.eh.funclets, *self.eh.stubs])
        self.funclets = [self.follow(rva, limit) for rva, limit in zip(band, [*band[1:], self.code.high])]
        while True:
            before = len(self.starts)
            self.walk()
            for body in [*self.bodies, *self.funclets]:
                for why, found in (("call", body.calls), ("tail", body.tails), ("pushed", body.pushed)):
                    for rva in found:
                        if rva < self.eh.start and (not body.start <= rva < body.last
                                                    or (why == "call" and rva not in body.sites)):
                            self.starts.setdefault(rva, why)
            if len(self.starts) == before:
                return self

    def walk(self) -> None:
        self.bodies, self.unread = [], []
        order = self.order = sorted(rva for rva, why in self.starts.items() if why != "data")
        at = self.code.low
        while at < self.eh.start:
            if self.code.byte(at) in PADDING and at not in self.starts:
                at += 1
                continue
            if at in self.library:
                limit = at + self.library[at].size
            else:
                limit = next((rva for rva in self.fixed[bisect_right(self.fixed, at):]), self.eh.start)
            body = self.follow(at, limit)
            if body is None:
                following = next(rva for rva in [*order, self.eh.start] if rva > at)
                self.unread.append((at, following))
                at = following
                continue
            self.bodies.append(body)
            at = body.last

    def follow(self, start: int, limit: int) -> Body | None:
        """The function at `start`, which ends before `limit`. Work is taken in address order, so that
        `body.end` always bounds one unbroken stretch of code."""
        code, body = self.code, Body(start, start)
        work: list[tuple[int, str]] = [(start, "start")]
        bounds: dict[int, int | None] = {start: None}
        switches: set[int] = set()
        front: Instruction | None = None
        held: set[int] = set()              # behind a call, where only a dword of the data says that a function starts
        while work or held:
            if not work:
                # Such a dword is a number when the function goes on behind it: a grey, 0x606060, in the editor.
                inside = {at for at in held if at < body.end}
                held -= inside
                if not inside:
                    break
                for at in inside:
                    heapq.heappush(work, (at, "branch"))
            at, how = heapq.heappop(work)
            if at in body.sites:
                continue
            if at != start and not self.belongs(body, at, how, limit):
                body.tails.add(at)
                continue
            bound = bounds.get(at)
            while at not in body.sites and at not in switches:
                step = code[at]
                if step is None:
                    return None
                body.sites.add(at)
                following = at + step.size
                body.end = max(body.end, following)
                if front and self.handlers.intersection(step.code):
                    body.blocks |= self.finally_blocks(front)
                front = step
                if step.bound is not None:
                    bound = step.bound
                for rva in step.code:
                    if rva in self.eh.stubs:
                        body.stub = rva
                        for label in self.eh.stubs[rva].labels:
                            heapq.heappush(work, (label, "catch"))
                    elif code.byte(at) == MOV_EAX and body.stub and self.eh.stubs[body.stub].labels:
                        heapq.heappush(work, (rva, "catch"))     # where a catch block goes on
                    else:
                        body.pushed.add(rva)
                if step.index is not None and bound is not None:
                    body.tables.append((step.index, bound + 1, "byte"))
                if step.flow == "call" and step.target is not None:
                    body.calls.add(step.target)
                    if step.target in body.blocks:
                        heapq.heappush(work, (step.target, "finally"))
                elif step.flow in ("jump", "branch") and step.target is not None:
                    bounds.setdefault(step.target, bound)
                    heapq.heappush(work, (step.target, step.flow))
                elif step.switch is not None:
                    switches.add(step.switch)   # ends the code in front, also behind a call that never returns
                    targets = self.table(step.switch)
                    body.tables.append((step.switch, 4 * len(targets), "jump"))
                    for target in targets:
                        heapq.heappush(work, (target, "switch"))
                if step.flow in ("jump", "end"):
                    break
                if self.gap(following) or (step.flow == "call" and following in self.starts):
                    if self.starts.get(following) == "data":
                        held.add(following)
                    break               # code behind a call that never returns
                at = following
                if at >= limit:
                    break
        if start in self.library:
            body.end = limit
        body.tables = sorted({table for table in body.tables if table[0] >= body.start})
        at = body.start
        for rva in sorted(body.sites):
            if rva > at:
                body.skipped.append((at, rva))
            at = max(at, rva + code[rva].size)
        return body

    def belongs(self, body: Body, at: int, how: str, limit: int) -> bool:
        """Whether a jump to `at` stays inside the function."""
        if at < body.start or at >= limit:
            return False
        if at < body.end or how in ("branch", "switch", "catch", "finally"):
            return True
        # Past everything reached so far: another function, when one starts on the way.
        after = bisect_right(self.order, body.end - 1)
        return at not in self.starts and not self.gap(body.end, at) and (
            after == len(self.order) or self.order[after] > at)

    def gap(self, at: int, before: int | None = None) -> bool:
        """Whether padding up to a 16-byte boundary stands at `at`."""
        end = -(-at // 16) * 16
        if end == at or (before is not None and end > before):
            return False
        return all(self.code.byte(rva) in PADDING for rva in range(at, end))

    def finally_blocks(self, push: Instruction) -> set[int]:
        """The blocks of __finally in the scope table that `push` names: records of the level around, the filter (0 for __finally)
        and the block."""
        found, image = set(), self.image
        for _, address, immediate in push.fields:
            at, level = address - image.base, 0
            while immediate and not image.in_text(at):
                around, how, block = struct.unpack("<iII", image.read(at, 12))
                if not -1 <= around < level or self.code.inside(block) is None or (how and self.code.inside(how) is None):
                    break
                if not how:
                    found.add(block - image.base)
                at, level = at + 12, level + 1
        return found

    def table(self, rva: int) -> list[int]:
        targets = []
        while rva + 4 <= self.code.high and (target := self.code.inside(self.code.dword(rva))) is not None:
            targets.append(target)
            rva += 4
        return targets


def pointers(code: Code, end: int) -> set[int]:
    """The values of aligned dwords of the data sections that could be function starts."""
    found = set()
    for name in (".rdata", ".data"):
        section = code.image.section(name)
        data = code.image.read(section.rva, section.stored // 4 * 4)
        for (value,) in struct.iter_unpack("<I", data):
            rva = code.inside(value)
            if rva is not None and rva < end and rva % 16 == 0:
                found.add(rva)
    return found
