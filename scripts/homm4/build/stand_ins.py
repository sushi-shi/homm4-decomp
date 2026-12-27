"""homm4.build.stand_ins - where SmartHeap and Miles lie in the executable, object by object, and what the code there refers to.

    config/retail/stand-ins.tsv  -->  Range: object 6, .text, from .. to
    the executable               -->  references(): (place, kind of relocation, address) for each field in a range

Our source makes the objects themselves. homm4.build.rebuilt compares them with these ranges, and what is not exact comes from there.
"""
from __future__ import annotations

import struct
from bisect import bisect_left
from collections import defaultdict
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.core import coff, tables, tsv
from homm4.core.pe import Pe
from homm4.core.project import SPEC, find_ci, toolchain


def imported(library: Path) -> dict[str, str]:
    """EnterCriticalSection, _EnterCriticalSection@4 -> __imp__EnterCriticalSection@4: a DLL exports either name."""
    return {short: name for name in coff.public_names(library) if name.startswith("__imp__")
            for short in (name[6:], name[7:].partition("@")[0])}


@cache
def system_imports() -> dict[str, str]:
    folder = toolchain(SPEC["toolchain"]["default"]) / "lib"
    return imported(find_ci(folder, "KERNEL32.LIB")) | imported(find_ci(folder, "USER32.LIB"))


class Range(NamedTuple):
    """A row of stand-ins.tsv: a section of one object of a library, or one function of it."""
    object: str
    section: str
    start: int
    end: int
    compiler: tuple[int, int] | None
    function: str = ""                      # the name of the function that it is

    def __contains__(self, rva: int) -> bool:
        return self.start <= rva < self.end


@cache
def ranges() -> dict[str, list[Range]]:
    """Library -> its ranges, object by object in the order in which LINK loaded them."""
    found = defaultdict(list)
    for row in tsv.read(tables.STAND_INS):
        compiler = None if row["compiler"] == "-" else tuple(map(int, row["compiler"].split("/")))
        found[row["library"]].append(Range(row["object"], row["section"], int(row["start"], 16), int(row["end"], 16), compiler))
    return found


def references(image: Pe, parts: list[Range]) -> dict[Range, list[tuple[int, int, int]]]:
    """Range of a library, a function or data -> what it refers to: (place, kind of relocation, address)."""
    functions, fields = {function.rva: function for function in tables.functions()}, tables.relocs()
    found = {}
    for part in parts:
        if part.section == ".text":
            sites = [(site, coff.DIR32, image.dword(site) - image.base)      # its switch tables hold addresses, too
                     for site in fields[bisect_left(fields, part.start):bisect_left(fields, part.end)]]
            for start in sorted(functions.keys() & range(part.start, part.end)):
                code = image.read(start, functions[start].code)
                for at in range(len(code) - 4):
                    jump = 1 if code[at] in (0xE8, 0xE9) else 2 if code[at] == 0x0F and code[at + 1] & 0xF0 == 0x80 else 0
                    if jump and at + jump + 4 <= len(code):
                        to = start + at + jump + 4 + struct.unpack_from("<i", code, at + jump)[0]
                        if to in functions and to not in part:
                            sites.append((start + at + jump, coff.REL32, to))
            found[part] = sorted(sites)
        elif part.section not in (".bss", "common"):
            found[part] = [(at, coff.DIR32, to) for at in range(-(-part.start // 4) * 4, part.end - 3, 4)
                           if (to := image.dword(at) - image.base) in functions or any(to in other for other in parts)]
    return found
