"""homm4.census.relocs - the absolute relocations LINK applied to .text.

The executable has no .reloc section, so the census decides which 4-byte
operand is an address. For the runtime the library objects say it. Elsewhere:

    displacement                   an address, when it lies in a section
    immediate in .rdata or .data   an address (no number of the game falls there; of the editor
                                   some do: `NUMBERS`, and the fields of numbers.tsv, kept by hand)
    immediate in .text             an address only where a function, funclet or
                                   stub starts, or where a catch block returns to
                                   (0x800000 is a flag, `and edx, offset _adler32`
                                   the choice between a function and 0)
    switch table                   one address in each entry

Relative branches need no rows: the instruction gives them.
"""
from __future__ import annotations

from homm4.census.functions import MOV_EAX, Census
from homm4.core import tables

#: Numbers of Windows that an image pushes and that lie in its data: SRCAND, the raster operation of BitBlt.
NUMBERS = {0x008800C6}


def sites(census: Census) -> dict[int, str]:
    """RVA of the field -> code or switch."""
    code, found = census.code, {}
    entries = {body.start for body in census.bodies} | {f.start for f in census.funclets}
    for function in census.library.values():
        found |= dict.fromkeys(function.fields, "code")
    for body in [*census.bodies, *census.funclets]:
        for rva, size, kind in body.tables:
            if kind == "jump":
                found |= dict.fromkeys(range(rva, rva + size, 4), "switch")
        if body.start in census.library:
            continue
        for at in body.sites:
            step = code[at]
            for offset, value, immediate in step.fields:
                target = code.inside(value)
                if target is None:
                    good = census.image.section_at(value - census.image.base) is not None and not (immediate and value in NUMBERS)
                elif immediate:
                    good = target in entries or (code.byte(at) == MOV_EAX and body.start <= target < body.end)
                else:
                    good = True
                if good:
                    found[at + offset] = "code"
    return {site: kind for site, kind in found.items() if site not in tables.numbers()}
