"""homm4.core.linker_map - what LINK wrote into a map.

    /map                 0001:00000660  ?f@@YAXXZ  00401660 f i  abbreviate_number.obj      one line for each symbol
    /mapinfo:fixups      FIXUPS: 62c44d c fffffe34 d b 53 ...

The first number of a FIXUPS line is an RVA, each further one the 32-bit distance from the one before it. They are the relative
fields only: calls, and jumps from one function to another. The addresses of variables, texts and vftables are not listed.
"""
from __future__ import annotations

import re
from typing import NamedTuple

LINE = re.compile(r"^ (\d{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8}) (f?) (i?)\s*(\S+)$", re.M)
BASE = re.compile(r"^ Preferred load address is ([0-9a-f]{8})", re.M)


class Symbol(NamedTuple):
    name: str
    rva: int
    function: bool
    object: str                 # without `.obj`
    library: str                # `-` for an object that stands on the command line


def symbols(text: str) -> list[Symbol]:
    """The public symbols and the static functions by address. A folded function has the address of the copy that was kept."""
    base, found = int(BASE.search(text)[1], 16), []
    for _, _, name, address, function, _, home in LINE.findall(text):
        library, _, member = home.rpartition(":")
        found.append(Symbol(name, int(address, 16) - base, bool(function), member.removesuffix(".obj"), library or "-"))
    return sorted(found, key=lambda symbol: symbol.rva)


def relative_fixups(text: str) -> list[int]:
    """The RVA of every relative field the linker filled in, in order."""
    found = set()
    for line in text.splitlines():
        if line.startswith("FIXUPS:"):
            at = 0
            for distance in line.split()[1:]:
                at = (at + int(distance, 16)) & 0xFFFFFFFF
                found.add(at)
    if not found:
        raise ValueError("the linker map has no FIXUPS lines")
    return sorted(found)
