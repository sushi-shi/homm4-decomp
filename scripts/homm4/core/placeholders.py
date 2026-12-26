"""homm4.core.placeholders - sections for functions of the vendors' libraries that LINK dropped and that we do not have.

    object of CL   | .data | .bss |
    with them      | .data | .bss | .text dropped: name, length, relocations, and cc cc cc ... for code | .text ... |

Our program has none of them, as the original has none. But until LINK drops them they stand in the list from which it chooses among
equal functions, and it loads what they name.
"""
from __future__ import annotations

import struct
from pathlib import Path

from homm4.core import coff, tsv

#: Code that LINK takes only if something names it, on a multiple of 16.
FLAGS = 0x60500020 | coff.COMDAT
NO_DUPLICATES = 1                       # what LINK does if two objects have the same function: an error


def fill(section: coff.Section, relocations: int, leads: list[tuple[coff.Symbol, int]], anchor: coff.Symbol) -> None:
    """NO CODE, and the relocations one behind the other. What more there were than names has the section itself."""
    leads = [*leads, *[(anchor, 0)] * (relocations - len(leads))]
    section.data = b"".join(struct.pack("<I", value) for _, value in leads).ljust(section.size, b"\xCC")
    section.relocations = [coff.Relocation(4 * at, lead, coff.DIR32) for at, (lead, _) in enumerate(leads)]


def about(section: coff.Section) -> bytes:
    """What a COMDAT section says of itself in the symbol table, without a checksum."""
    return struct.pack("<IHHIHB3x", section.size, len(section.relocations), 0, 0, 0, NO_DUPLICATES)


def add(path: Path, table: Path) -> None:
    """The functions of the table that belong to this object of a C file, behind what the compiler wrote."""
    rows = [row for row in tsv.read(table) if row["object"] == path.name.partition(".")[0]]
    one, outside = coff.Coff.read(path), {}
    for number, row in enumerate(rows, len(one.sections) + 1):
        section = coff.Section(".text", FLAGS, b"", int(row["length"]))
        anchor = coff.Symbol(".text", 0, number, 0, coff.STATIC)
        needs = () if row["refers_to"] == "-" else row["refers_to"].split()
        leads = [(outside.setdefault(text, coff.Symbol(text, 0, 0, 0, coff.EXTERNAL)), 0) for text in needs]
        fill(section, int(row["relocs"]), leads, anchor)
        anchor.aux = about(section)
        storage = coff.STATIC if row["state"] == "static" else coff.EXTERNAL
        one.sections.append(section)
        one.symbols += [anchor, coff.Symbol(row["name"], 0, number, coff.FUNCTION_TYPE, storage)]
    if rows:
        one.symbols += outside.values()
        path.write_bytes(one.write())
