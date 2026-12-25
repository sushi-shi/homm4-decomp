"""homm4.mac.program - the functions of the Mac program, and what each of them does that a source text decides.

    code --> starts: targets of `bl`, transition vectors, and what follows a return and its padding
         --> for each function its events in their order:

             call    ADDRESS     a function of the program
             import  NAME        a function of a system library, through the linker's glue
             virtual SLOT        a virtual call; the slot counts from 0
             text    TEXT        a string constant
             data    ADDRESS     another object of the data section

The program has no symbols. Its virtual tables name their class, as RTTI does.
"""
from __future__ import annotations

import re
import struct
from bisect import bisect_left
from collections import Counter
from dataclasses import dataclass, field
from functools import cache
from typing import NamedTuple

from homm4.core.project import ROOT, SPEC
from homm4.mac.pef import CODE, DATA, Import, Pef, Place

ROW = SPEC["inputs"]["mac-2_2"]
PATH = ROOT / ROW["path"]
RETURN, NO_CODE, SAVES_LINK = 0x4E800020, 0, 0x7C0802A6
TEXT = re.compile(rb"[\x20-\x7e\t\r\n\x80-\xff]{2,}\0")
TYPE = re.compile(rb"[A-Za-z_@*][ -~]*\0")


class Event(NamedTuple):
    kind: str
    what: int | str
    at: int             # offset in the function


@dataclass
class Function:
    start: int
    size: int
    events: list[Event] = field(default_factory=list)
    numbers: Counter[int] = field(default_factory=Counter)      # immediate operands
    fields: Counter[int] = field(default_factory=Counter)       # displacements of loads and stores, without those of the stack


class Table(NamedTuple):
    """A virtual table."""
    type: str
    offset: int                 # of the subobject
    entries: list[int | None]   # 0 for an import, None for a pure virtual function


def signed(value: int, bits: int) -> int:
    return value - (1 << bits) if value >> bits - 1 & 1 else value


class Program:
    def __init__(self) -> None:
        if not PATH.is_file():
            raise SystemExit(f"[mac] {ROW['path']} is missing: `homm4 init {ROW['option']} FILE` stages the {ROW['name']}")
        self.pef = Pef(PATH)
        code = self.pef.code
        self.words = struct.unpack(f">{len(code) // 4}I", code[:len(code) & ~3])
        self.glue: dict[int, str] = {}
        self.functions: dict[int, Function] = {}
        self._find()
        self.thunks = self._thunks()
        self.virtual = self._dispatcher()
        for function in self.functions.values():
            self._read(function)
        #: The initializer of each unit that has one, in the order of the link. It is the last function of its unit.
        self.initializers = self._initializers()

    # ------------------------------------------------------------------ functions
    def target(self, at: int) -> int | None:
        """Where the `bl` at this word leads."""
        word = self.words[at]
        if word >> 26 != 18 or not word & 1 or word & 2:
            return None
        there = 4 * at + signed(word & 0x3FFFFFC, 26)
        return there if 0 <= there < 4 * len(self.words) else None

    def _find(self) -> None:
        words = self.words
        starts = {there for at in range(len(words)) if (there := self.target(at)) is not None}
        # a vector is a pointer to the function and the table of contents; the other pointers into the code are those of a `switch`
        pointers, contents = self.pef.pointers, Place(DATA, self.pef.toc)
        starts |= {place.offset for at, place in pointers.items() if isinstance(place, Place) and place.section == CODE
                   and place.offset < 4 * len(words) and pointers.get(at + 4) == contents}
        for at, word in enumerate(words[:-5]):
            if word == RETURN:
                after = at + 1
                while after % 4 and after < len(words) and words[after] == NO_CODE:
                    after += 1
                if after % 4 == 0 and words[after] != NO_CODE and (after > at + 1 or words[after] == SAVES_LINK):
                    starts.add(4 * after)
        order = sorted(starts)
        for start, end in zip(order, [*order[1:], 4 * len(words)]):
            last = end // 4
            while last > start // 4 + 1 and words[last - 1] == NO_CODE:
                last -= 1
            if name := self._glued(start // 4):
                self.glue[start] = name
            else:
                self.functions[start] = Function(start, 4 * last - start)

    def _glued(self, at: int) -> str | None:
        """The import that this glue leads to: lwz r12, N(r2); stw r2, 20(r1); ..."""
        if self.words[at] >> 16 == 0x8182 and self.words[at + 1:at + 2] == (0x90410014,):
            place = self.pef.pointers.get(self.pef.toc + signed(self.words[at] & 0xFFFF, 16))
            return place.name if isinstance(place, Import) else None
        return None

    def _dispatcher(self) -> int:
        """The function that is called right after a load of r12 most often."""
        count = Counter(there for at in range(1, len(self.words)) if (there := self.target(at)) is not None
                        and self.words[at - 1] >> 21 == 32 << 5 | 12)
        return count.most_common(1)[0][0]

    def _initializers(self) -> list[int]:
        """The program calls them one behind another before main. The longest such row is found by its size."""
        best, row = [], []
        for at in range(len(self.words)):
            there = self.target(at)
            if there is not None:
                row = [*row, there] if row and there > row[-1] else [there]
                best = max(best, row, key=len)
            else:
                row = []
        return best

    def system(self, start: int, depth: int = 2) -> bool:
        """Whether the function calls the Mac's system, itself or in what it calls."""
        own = {name.name for name in self.pef.imports if not name.library.startswith(("MSL", "ZShared"))}
        events = self.functions[start].events
        return (any(event.kind == "import" and event.what in own for event in events)
                or depth > 0 and any(event.kind == "call" and self.system(event.what, depth - 1) for event in events))

    def unit(self, start: int) -> int:
        """The number of the unit that holds the function; units without an initializer count with the next one."""
        return bisect_left(self.initializers, start)

    # ------------------------------------------------------------------ data
    def text(self, offset: int) -> str | None:
        found = TEXT.match(self.pef.data, offset, offset + 2000)
        return found.group()[:-1].decode("latin-1") if found else None

    def vector(self, offset: int) -> int | None:
        """The function of a transition vector."""
        place = self.pef.pointers.get(offset)
        return self.thunks.get(place.offset, place.offset) if isinstance(place, Place) and place.section == CODE else None

    def _thunks(self) -> dict[int, int]:
        """What a table of a second base holds: `addi r3,r3,-OFFSET` and a jump to the function. Not a function of the source."""
        found = {}
        for start, function in self.functions.items():
            first, jump = self.words[start // 4:start // 4 + 2] if function.size == 8 else (0, 0)
            if first >> 16 == 0x3863 and jump >> 26 == 18 and not jump & 3:
                there = start + 4 + signed(jump & 0x3FFFFFC, 26)
                if there in self.functions:
                    found[start] = there
        for start in found:
            del self.functions[start]
        return found

    @cache
    def tables(self) -> dict[int, Table]:
        """The virtual tables: a pointer to {name, bases}, the offset, and the vectors of the functions."""
        pointers, data, types = self.pef.pointers, self.pef.data, {}
        for at, place in pointers.items():
            if isinstance(place, Place) and place.section == DATA and (name := TYPE.match(data, place.offset, place.offset + 600)):
                types[at] = name.group()[:-1].decode("latin-1")
        starts = {at for at, place in pointers.items() if isinstance(place, Place) and place.section == DATA and place.offset in types}
        # an object that something points at begins there, so a table ends there
        ends = starts | {place.offset for place in pointers.values() if isinstance(place, Place) and place.section == DATA}
        found = {}
        for at in sorted(starts):
            entries, here = [], at + 8
            while here + 4 <= len(data) and (here == at + 8 or here not in ends):
                if (entry := pointers.get(here)) is None:
                    if data[here:here + 4] != bytes(4):
                        break
                    start = None                    # a pure virtual function
                else:
                    start = 0 if isinstance(entry, Import) else self.vector(entry.offset) if entry.section == DATA else None
                    if start is None:
                        break
                entries.append(start)
                here += 4
            while entries and entries[-1] is None:
                entries.pop()
            if entries:
                found[at] = Table(types[pointers[at].offset], struct.unpack_from(">i", data, at + 4)[0], entries)
        return found

    # ------------------------------------------------------------------ events
    def _read(self, function: Function) -> None:
        """Follow the registers that hold an address of the data section. A call destroys r0 and r3 to r12."""
        pointers, start = self.pef.pointers, function.start // 4
        held: dict[int, int] = {2: self.pef.toc}
        numbers: dict[int, int] = {}
        slot, events = None, function.events

        def forget(register: int) -> None:
            held.pop(register, None)
            numbers.pop(register, None)

        for at in range(start, start + function.size // 4):
            word = self.words[at]
            kind, rt, ra, low = word >> 26, word >> 21 & 31, word >> 16 & 31, signed(word & 0xFFFF, 16)
            here = 4 * (at - start)
            if kind == 18 and word & 1:
                there = self.target(at)
                if there == self.virtual:
                    events.append(Event("virtual", (slot - 8) // 4 if slot is not None else -1, here))
                elif there in self.glue:
                    events.append(Event("import", self.glue[there], here))
                elif there is not None:
                    events.append(Event("call", self.thunks.get(there, there), here))
                for register in (0, *range(3, 13)):
                    forget(register)
                slot = None
            elif kind == 32:        # lwz
                place = pointers.get(held[ra] + low) if ra in held else None
                if ra not in held and ra != 1:
                    function.fields[low] += 1
                forget(rt)
                if rt == 12:
                    slot = low
                if isinstance(place, Place) and place.section == DATA:
                    held[rt] = place.offset
                    self._refer(events, place.offset, here)
            elif kind == 14:        # addi, li
                value = low + numbers[ra] if ra in numbers and ra else low
                base = held.get(ra) if ra else None
                forget(rt)
                if base is not None:
                    held[rt] = base + low
                    self._refer(events, base + low, here)
                elif ra == 0:
                    numbers[rt] = value
                    function.numbers[value] += 1
                elif ra != 1:
                    function.numbers[low] += 1
            elif kind == 15:        # addis, lis
                forget(rt)
                if ra == 0:
                    numbers[rt] = signed((word & 0xFFFF) << 16, 32)
            elif kind in (10, 11):  # cmpli, cmpi
                function.numbers[low] += 1
            elif kind in range(33, 56):
                if ra not in held and ra != 1:
                    function.fields[low] += 1
                if kind in (33, 34, 35, 40, 41, 42, 43):
                    forget(rt)
            elif kind == 31:
                if word >> 1 & 0x3FF == 444 and rt == word >> 11 & 31:      # mr ra, rt
                    copy, number = held.get(rt), numbers.get(rt)
                    forget(ra)
                    if copy is not None:
                        held[ra] = copy
                    if number is not None:
                        numbers[ra] = number
                elif word >> 1 & 0x3FF in (28, 24, 60, 124, 316, 412, 476, 536, 792, 824, 922, 954, 26, 284):
                    forget(ra)
                elif word >> 1 & 0x3FF not in (0, 32, 151, 183, 215, 247, 407, 439, 467):
                    forget(rt)
            elif kind in (20, 21, 23, 24, 25, 26, 27, 28, 29):
                forget(ra)
            elif kind in (7, 8, 12, 13):
                forget(rt)

    def _refer(self, events: list[Event], place: int, here: int) -> None:
        text = self.text(place)
        events.append(Event("data", place, here) if text is None else Event("text", text, here))


@cache
def program() -> Program:
    return Program()
