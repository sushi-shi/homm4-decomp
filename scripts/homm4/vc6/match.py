"""homm4.vc6.match - find the instructions and data of one build of a DLL in another build of it.

    1. instructions as text, without relocated operands and branch targets
    2. runs of equal text around 8 instructions that occur once in each build
    3. along the calls, jumps and pointers of what is paired
    4. between two paired neighbours
    5. steps 2 to 4 again without the offsets of record fields, which moved in C1XX
    6. a data address goes where the operands of paired instructions say

A pair is one to one, and every rule asks both builds. No address is ever shifted by a constant.
"""
from __future__ import annotations

import re
from bisect import bisect_right
from collections import Counter, defaultdict
from difflib import SequenceMatcher

import capstone

from homm4.core.pe import Pe

RUN = 8                 # instructions that make a run unique
GAP = 600               # the longest stretch between two pairs that step 4 looks at
FIELD = re.compile(r"(\[e[a-z]{2}(?: \+ e[a-z]{2}(?:\*\d)?)?) [+-] (?:0x[0-9a-f]+|\d+)\]")


class Code:
    """The .text section as parallel lists, one item for each instruction or dword of a switch table."""

    def __init__(self, pe: Pe):
        self.pe, self.relocated = pe, set(pe.fixups())
        self._sweep(set())
        self._sweep(self._functions())          # behind a table of bytes the first sweep can be out of step
        self.index = {at: i for i, at in enumerate(self.at)}
        self.loose = [FIELD.sub(r"\1 + D]", text) for text in self.text]
        self.entries = {self.index[at] for at in self._functions() if at in self.index}
        self.targets = {to for to in (*self.jumps, *self.refers) if to is not None and pe.in_text(to)}

    def _functions(self) -> set[int]:
        called = {to for text, to in zip(self.text, self.jumps) if text.startswith("call")}
        pointed = {to for text, to in zip(self.text, self.refers) if text != "dd"}
        return {at for at in called | pointed if at is not None and self.pe.in_text(at)}

    def _add(self, at: int, size: int, text: str, refers: int | None = None, jumps: int | None = None) -> None:
        for column, value in zip((self.at, self.size, self.text, self.refers, self.jumps),
                                 (at, size, text, refers, jumps)):
            column.append(value)

    def _sweep(self, functions: set[int]) -> None:
        self.at: list[int] = []
        self.size: list[int] = []
        self.text: list[str] = []
        self.refers: list[int | None] = []      # the RVA in a relocated operand
        self.jumps: list[int | None] = []       # the target of a call or branch
        pe, relocated = self.pe, self.relocated
        start, end = pe.text.rva, pe.text.rva + pe.text.stored
        data, at = pe.read(start, end - start), start
        disassembler = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        while at < end:
            if at in relocated:                 # a dword of a switch table
                self._add(at, 4, "dd", pe.dword(at) - pe.base)
                at += 4
                continue
            before = at
            for at_, size, name, operands in disassembler.disasm_lite(data[at - start:at - start + 4096], at):
                if at_ in relocated or not functions.isdisjoint(range(at_ + 1, at_ + size)):
                    break
                refers = jumps = None
                site = next((site for site in range(at_ + 1, at_ + size) if site in relocated), None)
                if site is not None:
                    value = pe.dword(site)
                    refers, operands = value - pe.base, operands.replace(hex(value), "R")
                if operands.startswith("0x") and (name[0] == "j" or name == "call"):
                    jumps, operands = int(operands, 16), "T"
                self._add(at_, size, f"{name} {operands}", refers, jumps)
                at = at_ + size
            if at == before:
                self._add(at, 1, "db")
                at += 1

    def item(self, rva: int) -> int:
        """The item that holds an address."""
        return bisect_right(self.at, rva) - 1


class Match:
    def __init__(self, a: Code, b: Code):
        self.a, self.b = a, b
        self.there: list[int | None] = [None] * len(self.a.at)
        self.back: list[int | None] = [None] * len(self.b.at)
        self.how: dict[int, str] = {}
        for column, how in (("text", "same"), ("loose", "fields")):
            ta, tb = getattr(self.a, column), getattr(self.b, column)
            self._runs(ta, tb, how)
            while self._follow(ta, tb, how) + self._between(ta, tb):
                pass
        self.data, self.split = self._data()

    # ------------------------------------------------------------ pairs of instructions
    def _pair(self, i: int, j: int, how: str) -> None:
        self.there[i], self.back[j], self.how[i] = j, i, how

    def _extend(self, i: int, j: int, step: int, ta: list[str], tb: list[str]) -> int:
        """How many further items are equal and free in one direction, inside one function."""
        count, a, b = 0, self.a.entries, self.b.entries
        while True:
            if step < 0 and (i in a or j in b):
                return count
            i, j = i + step, j + step
            if not (0 <= i < len(ta) and 0 <= j < len(tb)) or ta[i] != tb[j] \
                    or self.there[i] is not None or self.back[j] is not None or step > 0 and (i in a or j in b):
                return count
            count += 1

    def _runs(self, ta: list[str], tb: list[str], how: str) -> None:
        def once(text: list[str], entries: set[int], free: list[int | None]) -> dict[tuple[str, ...], int]:
            seen: dict[tuple[str, ...], int] = {}
            for i in range(len(text) - RUN + 1):
                if all(x is None for x in free[i:i + RUN]) and entries.isdisjoint(range(i + 1, i + RUN)):
                    key = tuple(text[i:i + RUN])
                    seen[key] = -1 if key in seen else i
            return {key: i for key, i in seen.items() if i >= 0}

        ours, theirs = once(ta, self.a.entries, self.there), once(tb, self.b.entries, self.back)
        diagonals = defaultdict(list)
        for key, i in ours.items():
            if (j := theirs.get(key)) is not None:
                diagonals[j - i].append(i)
        runs = []
        for shift, starts in diagonals.items():
            covered = -1
            for i in sorted(starts):
                if i >= covered:
                    low = i - self._extend(i, i + shift, -1, ta, tb)
                    covered = i + 1 + self._extend(i, i + shift, 1, ta, tb)
                    runs.append((covered - low, low, shift))
        for length, low, shift in sorted(runs, reverse=True):
            for i in range(low, low + length):
                if self.there[i] is None and self.back[i + shift] is None:
                    self._pair(i, i + shift, how)

    def _votes(self) -> dict[int, int]:
        """Where paired instructions refer to: item -> item, when nothing contradicts it in either build."""
        a, b, ahead, behind = self.a, self.b, defaultdict(set), defaultdict(set)
        for i, j in enumerate(self.there):
            if j is None:
                continue
            for ours, theirs in ((a.jumps[i], b.jumps[j]), (a.refers[i], b.refers[j])):
                if ours in a.index and theirs in b.index:
                    p, q = a.index[ours], b.index[theirs]
                    ahead[p].add(q)
                    behind[q].add(p)
        return {p: min(q) for p, q in ahead.items() if len(q) == 1 and len(behind[min(q)]) == 1}

    def _follow(self, ta: list[str], tb: list[str], how: str) -> int:
        found = 0
        for i, j in self._votes().items():
            if self.there[i] is not None or self.back[j] is not None:
                continue
            if ta[i] == tb[j]:
                for k in range(1 + self._extend(i, j, 1, ta, tb)):
                    self._pair(i + k, j + k, how)
                    found += 1
            elif i in self.a.entries and j in self.b.entries:
                self._pair(i, j, "called")      # a function that begins with another instruction now
                found += 1
        return found

    def _between(self, ta: list[str], tb: list[str]) -> int:
        """Pairs in the gaps between two pairs that stand in the same order."""
        found, last = 0, None
        for i, j in enumerate(list(self.there)):
            if j is None:
                continue
            if last is not None:
                low, start = last + 1, self.there[last] + 1
                if 0 < i - low <= GAP and 0 < j - start <= GAP and not any(
                        x is not None for x in self.back[start:j]):
                    found += self._gap(low, i, start, j, ta, tb)
            last = i
        return found

    def _gap(self, low: int, high: int, start: int, end: int, ta: list[str], tb: list[str]) -> int:
        found, at, to = 0, low, start
        blocks = SequenceMatcher(None, ta[low:high], tb[start:end], autojunk=False).get_matching_blocks()
        for ours, theirs, length in blocks:
            ours, theirs = low + ours, start + theirs
            # What stands between two blocks and has the same instructions, but another constant.
            if ours - at == theirs - to and all(
                    ta[at + k].split(" ")[0] == tb[to + k].split(" ")[0] for k in range(ours - at)):
                for k in range(ours - at):
                    self._pair(at + k, to + k, "changed")
                    found += 1
            if length >= 2 or length == high - low or length == end - start:
                for k in range(length):
                    self._pair(ours + k, theirs + k, "between")
                    found += 1
            at, to = ours + length, theirs + length
        return found

    # ------------------------------------------------------------ addresses
    def _data(self) -> tuple[dict[int, int], dict[int, Counter]]:
        ahead, behind = defaultdict(Counter), defaultdict(set)
        for i, j in enumerate(self.there):
            if j is not None and self.a.refers[i] is not None and self.b.refers[j] is not None:
                ahead[self.a.refers[i]][self.b.refers[j]] += 1
                behind[self.b.refers[j]].add(self.a.refers[i])
        single = {x: min(y) for x, y in ahead.items() if len(y) == 1 and len(behind[min(y)]) == 1}
        return single, {x: y for x, y in ahead.items() if x not in single}

    def code(self, rva: int) -> tuple[int, str] | None:
        """The address of the same instruction in the other build, and how it was found."""
        i = self.a.item(rva)
        j = self.there[i]
        if j is None or self.a.at[i] != rva:
            return None
        return self.b.at[j], self.how[i]
