"""homm4.census.eh - the exception band at the end of .text, read from its FuncInfo records.

    function   push offset stub                 (its prologue)
    stub       mov eax, offset FuncInfo ; jmp ___CxxFrameHandler       10 bytes
    FuncInfo   magic, states, unwind map, tries, try map, ...
    unwind map       {next state, funclet or 0} for each state
    try map          {low, high, catch high, catches, handlers}
    handler          {flags, type, displacement, catch block}

A function's funclets stand in front of its stub. Its catch blocks stand in
its own body; each ends with `mov eax, offset L ; ret`, where L is the place
in the body to go on from.
"""
from __future__ import annotations

import re
import struct
from dataclasses import dataclass

from homm4.core.pe import Pe

MAGIC = 0x19930520
STUB = 10


@dataclass(frozen=True)
class Stub:
    rva: int
    info: int
    states: tuple[tuple[int, int], ...]     # next state, funclet or 0
    tries: tuple[tuple, ...]                # low, high, catch high, ((flags, type, displacement, block), ...)
    labels: tuple[int, ...]                 # its catch blocks


class Band:
    def __init__(self, image: Pe):
        self.image = image
        self.stubs: dict[int, Stub] = {}
        text = image.read(image.text.rva, image.text.size)
        for found in re.finditer(rb"(?=\xb8(....)\xe9)", text, re.S):
            info = struct.unpack("<I", found[1])[0] - image.base
            section = image.section_at(info) if info >= 0 else None
            if section and section.name in (".rdata", ".data") and image.dword(info) == MAGIC:
                rva = image.text.rva + found.start()
                self.stubs[rva] = Stub(rva, info, *self.record(info))
        self.funclets = sorted({funclet for stub in self.stubs.values()
                                for _, funclet in stub.states if funclet})
        self.start = min([*self.funclets, *self.stubs])

    def record(self, rva: int) -> tuple:
        image = self.image
        _, count, unwind, tries, blocks = struct.unpack("<5I", image.read(rva, 20))
        states = []
        for i in range(count):
            following, action = struct.unpack("<iI", image.read(unwind - image.base + 8 * i, 8))
            states.append((following, action - image.base if action else 0))
        found, labels = [], []
        for i in range(tries):
            low, high, last, catches, handlers = struct.unpack("<5I", image.read(blocks - image.base + 20 * i, 20))
            catch = []
            for j in range(catches):
                flags, kind, displacement, block = struct.unpack(
                    "<IIiI", image.read(handlers - image.base + 16 * j, 16))
                catch.append((flags, kind, displacement, block - image.base))
                labels.append(block - image.base)
            found.append((low, high, last, tuple(catch)))
        return tuple(states), tuple(found), tuple(labels)
