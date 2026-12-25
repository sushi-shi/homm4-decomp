"""homm4.core.linker_map - what LINK wrote into a map.

    /map                 0001:00000660  ?f@@YAXXZ  00401660 f i  abbreviate_number.obj      one line for each symbol
    /mapinfo:fixups      FIXUPS: 62c44d c fffffe34 d b 53 ...
                         0002:00000370 0002b4cdH .rdata                  DATA                   one line for each section

The first number of a FIXUPS line is an RVA, each further one the 32-bit distance from the one before it. They are the relative
fields only: calls, and jumps from one function to another. The addresses of variables, texts and vftables are not listed.
"""
from __future__ import annotations

import re
from collections import defaultdict
from typing import NamedTuple

LINE = re.compile(r"^ (\d{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8}) (f?) (i?)\s*(\S+)$", re.M)
PART = re.compile(r"^ (\d{4}):([0-9a-f]{8}) ([0-9a-f]{8})H (\S+)", re.M)
STATICS = "\n Static symbols"
BASE = re.compile(r"^ Preferred load address is ([0-9a-f]{8})", re.M)


class Symbol(NamedTuple):
    name: str
    rva: int
    function: bool
    object: str                 # without `.obj`
    library: str                # `-` for an object that stands on the command line
    inline: bool = False        # a copy in any other object is as good
    static: bool = False
    section: str = "-"          # `.rdata`, `.rdata$r`: what the object calls it
    offset: int = 0             # in that section


def symbols(text: str) -> list[Symbol]:
    """The public symbols and the static functions by address. A folded function has the address of the copy that was kept."""
    base, found, parts = int(BASE.search(text)[1], 16), [], defaultdict(list)
    for number, start, length, name in PART.findall(text):
        parts[number].append((int(start, 16), int(length, 16), name))
    statics = text.find(STATICS) if STATICS in text else len(text)
    for match in LINE.finditer(text):
        number, start, name, address, function, inline, home = match.groups()
        library, _, member = home.rpartition(":")
        at = int(start, 16)
        low, _, section = next((part for part in parts[number] if part[0] <= at < part[0] + part[1]), (0, 0, "-"))
        found.append(Symbol(name, int(address, 16) - base, bool(function), member.removesuffix(".obj"), library or "-",
                            bool(inline), match.start() > statics, section, at - low))
    return sorted(found, key=lambda symbol: symbol.rva)


def lengths(text: str) -> dict[str, int]:
    """The length of each section of the objects in the image."""
    return {name: int(length, 16) for _, _, length, name in PART.findall(text)}


def data(text: str) -> list[tuple[Symbol, int]]:
    """What has a name in .rdata, .data and .bss, by address, and how far it is to the next name."""
    found = [symbol for symbol in symbols(text) if symbol.section in (".rdata", ".data", ".bss")]
    ends = lengths(text)
    return [(symbol, (after.offset if after and after.section == symbol.section else ends[symbol.section]) - symbol.offset)
            for symbol, after in zip(found, [*found[1:], None])]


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
