"""homm4.census.libraries - the functions of the C and C++ runtime, found by their bytes.

The runtime stands behind the game's objects. An object of LIBCMT packs all its
functions into one section, so padding does not separate them; but we have the
library itself. A section of a library object is looked for in that part of
.text with its relocated fields masked:

    object   55 8b ec e8 .. .. .. .. 83 c4 04 5d c3
    image    55 8b ec e8 1f 02 00 00 83 c4 04 5d c3

A section gives the start, size and absolute relocations of each of its
functions, and their names when no other section of the libraries has the same
bytes (memcpy and memmove do).
"""
from __future__ import annotations

from collections import defaultdict
from dataclasses import dataclass

from homm4.core import coff
from homm4.core.pe import Pe
from homm4.core.project import toolchain

LIBRARIES = (("msvc6-sp5", "LIBCMT.LIB"), ("msvc6-sp5", "LIBCPMT.LIB"))
#: The first function of the runtime. In front of it the game's own objects
#: hold copies of the C++ library's templates.
FIRST = "?_JumpToContinuation@@YGXPAXPAUEHRegistrationNode@@@Z"
#: Fewer fixed bytes than this fit too many places.
ENOUGH = 12


@dataclass(frozen=True)
class Function:
    rva: int
    size: int
    name: str                   # empty when two library functions have these bytes
    library: str
    member: str
    fields: tuple[int, ...]     # RVAs of its absolute relocations


def runs(section: coff.Section) -> list[tuple[int, bytes]]:
    """The stretches of a section between its relocated fields."""
    result, at = [], 0
    for offset in [*sorted(fixup.offset for fixup in section.relocations), section.size]:
        if offset > at:
            result.append((at, section.data[at:offset]))
        at = offset + 4
    return result


def places(data: bytes, fixed: list[tuple[int, bytes]]) -> list[int]:
    offset, longest = max(fixed, key=lambda run: len(run[1]))
    found, at = [], data.find(longest)
    while at >= 0:
        start = at - offset
        if start >= 0 and all(data[start + o:start + o + len(run)] == run for o, run in fixed):
            found.append(start)
        at = data.find(longest, at + 1)
    return found


def functions(object_: coff.Coff, number: int) -> list[tuple[int, int, str]]:
    """(offset, size, name) of each function of a code section."""
    section = object_.sections[number - 1]
    starts = {}
    # In an assembler file a function's inner labels look like static functions, but lack C's underscore.
    assembler = any(s.storage == coff.FILE and b".asm" in s.aux.lower() for s in object_.symbols)
    for symbol in object_.defined(number):
        inner = assembler and not symbol.name.startswith("_")
        if symbol.storage == coff.EXTERNAL or (symbol.type == coff.FUNCTION_TYPE and not inner):
            starts.setdefault(symbol.value, symbol.name)
    order = sorted(starts)
    result = []
    for start, end in zip(order, [*order[1:], section.size]):
        while end > start and section.data[end - 1] in (0x90, 0xCC):
            end -= 1
        result.append((start, end - start, starts[start]))
    return result


def find(image: Pe, low: int, high: int) -> list[Function]:
    data, found, claimed = image.read(low, high - low), [], defaultdict(list)
    for compiler, library in LIBRARIES:
        for member, body in coff.members(toolchain(compiler) / "lib" / library):
            object_ = coff.Coff.parse(body, member)
            for number, section in enumerate(object_.sections, 1):
                if not section.code or not section.data:
                    continue
                fixed = runs(section)
                if sum(len(run) for _, run in fixed) >= ENOUGH:
                    for at in places(data, fixed):
                        claimed[at].append((section, library, member, functions(object_, number)))
    end = 0
    for at in sorted(claimed):
        section, library, member, parts = max(claimed[at], key=lambda claim: claim[0].size)
        if at < end:
            continue                    # a short section inside a longer one
        end = at + section.size
        same = [claim for claim in claimed[at] if claim[0].size == section.size]
        known = len({claim[3][0][2] for claim in same}) == 1
        # fs:[__except_list] is relocated too, by zero.
        fields = [fixup.offset for fixup in section.relocations
                  if fixup.kind == coff.DIR32 and fixup.symbol.name != "__except_list"]
        found += [Function(low + at + start, length, name if known else "", library, member,
                           tuple(low + at + o for o in fields if start <= o < start + length))
                  for start, length, name in parts]
    runtime = next(function.rva for function in found if function.name == FIRST)
    return [function for function in found if function.rva >= runtime]
