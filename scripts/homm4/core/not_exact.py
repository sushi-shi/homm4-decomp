"""homm4.core.not_exact - NOT RECONSTRUCTED: until its source is exact, a function of a library gets the original's bytes for LINK.

    object of CL   | .text shi_growRegion | .text _shi_sysAllocPool1, ours         | ...
    for LINK       | .text shi_growRegion | .text _shi_sysAllocPool1, the original | ...
"""
from __future__ import annotations

import re
import struct
from pathlib import Path
from typing import NamedTuple

from homm4.core import coff, tsv
from homm4.core.pe import Pe


def unnumbered(name: str) -> str:
    """`_shi_largeBlock$S8581`, a static variable: the compiler counts them, so the table has them without the number."""
    return re.sub(r"(?<=\$S)\d+$", "", name)


class Field(NamedTuple):
    """Four bytes that LINK fills in."""
    offset: int
    kind: int
    symbol: coff.Symbol
    value: int                              # how far behind the symbol


def put(object_: coff.Coff, number: int, data: bytes, fields: list[Field]) -> None:
    """These bytes for those of a COMDAT section."""
    held = bytearray(data)
    for field in fields:
        struct.pack_into("<I", held, field.offset, field.value)
    section, anchor = object_.sections[number - 1], next(symbol for symbol in object_.symbols if symbol.section == number)
    section.data, section.size, section.lines = bytes(held), len(held), []
    section.relocations = [coff.Relocation(field.offset, field.symbol, field.kind) for field in fields]
    anchor.aux = struct.pack("<IH", len(held), len(fields)) + bytes(6) + anchor.aux[12:]


def replace(path: Path, table: Path, executable: Path) -> None:
    """The functions of the table that belong to this object."""
    rows = [row for row in tsv.read(table) if row["object"] == path.name.partition(".")[0]]
    if not rows:
        return
    object_, image = coff.Coff.read(path), Pe(executable)
    symbols = {unnumbered(symbol.name): symbol for symbol in object_.symbols}
    for row in rows:
        fields = [Field(int(offset, 16), int(kind), symbols[name], int(value))
                  for offset, kind, name, value in (field.split(":") for field in row["refers_to"].split())]
        put(object_, symbols[row["name"]].section, image.read(int(row["rva"], 16), int(row["size"])), fields)
    path.write_bytes(object_.write())
