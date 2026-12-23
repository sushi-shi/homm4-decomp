"""homm4.core.linker_map - what `link /map /mapinfo:fixups` wrote about its fixups.

    FIXUPS: 62c44d c fffffe34 d b 53 ...

The first number of a line is an RVA, each further one the 32-bit distance from the one before
it. They are the relative fields only: calls, and jumps from one function to another. The addresses of
variables, texts and vftables are not listed.
"""
from __future__ import annotations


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
