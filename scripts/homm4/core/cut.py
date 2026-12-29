"""homm4.core.cut - the libraries that nobody can compile, cut out of the program that they were linked into.

Objective Toolkit and the Foundation Library of the campaign editor are in no SDK. Three tables say where they stand in the program
and what LINK has to fill in anew. They hold places, sizes and names, and no byte of the program: those come out of the user's own copy.

    toolkit-sections.tsv    | .text of toolkit.obj: 0x3777b6 bytes at 0x280045 |
    toolkit-names.tsv       | what the object defines and needs, in its order  |
    toolkit-fields.tsv      | the 4 bytes at 0x1c: the address of a name       |
                                        |
    the program  -- the bytes there, with the addend in each field --> toolkit.lib, foundation.lib

An object is `library/member`, or a file name alone for one that stands by itself on LINK's line. `place` is the address in the
program; `-` for data that is all zero, `fields` for a section in which LINK fills in everything, and a text in quotes for itself.
`homm4 clean` writes the tables from what homm4.build.stingray hands to LINK, and compares what comes back (homm4.clean.editor).
"""
from __future__ import annotations

import struct
from collections import defaultdict
from pathlib import Path

from homm4.core import coff, tsv
from homm4.core.pe import Pe

SECTIONS, NAMES, FIELDS = "toolkit-sections.tsv", "toolkit-names.tsv", "toolkit-fields.tsv"
ZERO, FILLED = "-", "fields"


def contents(place: str, size: int, program: Pe) -> bytes:
    if place == ZERO:
        return b""
    if place == FILLED:
        return bytes(size)
    return place[1:-1].encode("latin-1") if place.startswith('"') else program.read(int(place, 16), size)


def objects(folder: Path, program: Pe) -> dict[str, coff.Coff]:
    """The objects of the tables, in their order."""
    found: dict[str, coff.Coff] = defaultdict(coff.Coff)
    sections: list[tuple] = [()]                # (its object, its number there, the section), by its row from 1
    for row in tsv.read(folder / SECTIONS):
        size, object_ = int(row["size"], 16), found[row["object"]]
        object_.sections.append(coff.Section(row["section"], int(row["flags"], 16), contents(row["place"], size, program), size))
        sections.append((row["object"], len(object_.sections), object_.sections[-1]))
    names, places = defaultdict(list), {}       # the names of an object; the place of each in its table, where some take two
    for row in tsv.read(folder / NAMES):
        section, own = int(row["section"]), names[row["object"]]
        symbol = coff.Symbol(row["name"], int(row["value"], 16), sections[section][1] if section > 0 else section, int(row["type"]),
                             int(row["storage"]))
        if row["alias_of"] != "-":              # LINK takes that name where nobody defines this one
            symbol.aux = struct.pack("<II10x", places[own[int(row["alias_of"])]], coff.ALIAS)
        elif row["record"] != "-":
            symbol.aux = bytes.fromhex(row["record"])
        places[symbol] = places[own[-1]] + 1 + len(own[-1].aux) // 18 if own else 0
        own.append(symbol)
    for name, own in names.items():
        found[name].symbols = own
    fields = defaultdict(list)
    for row in tsv.read(folder / FIELDS):
        fields[int(row["section"])].append((int(row["offset"], 16), int(row["name"]), int(row["kind"]), int(row["addend"], 16)))
    for number, rows in fields.items():
        home, _, section = sections[number]
        data, own = bytearray(section.data), names[home]
        for offset, name, kind, addend in rows:
            struct.pack_into("<I", data, offset, addend)
            section.relocations.append(coff.Relocation(offset, own[name], kind))
        section.data = bytes(data)
    return dict(found)


def write(folder: Path, program: Pe, out: Path) -> list[str]:
    """Write the libraries, and the objects that stand by themselves, into `out`: their file names."""
    files = defaultdict(list)
    for name, object_ in objects(folder, program).items():
        file, _, member = name.partition("/")
        files[file].append((member, object_.write()))
    out.mkdir(parents=True, exist_ok=True)
    for file, members in files.items():
        if members[0][0]:
            coff.archive(out / file, members)
        else:
            (out / file).write_bytes(members[0][1])
    return list(files)
