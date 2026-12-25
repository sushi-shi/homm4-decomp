#!/usr/bin/env python3
"""Write what the build needs beside the sources.

    retail_inputs.py [heroes4.exe] [--out FOLDER] [--exact]

    heroes4.ico, hand.cur     the pictures of src/game/heroes4.rc: those of your heroes4.exe, or grey ones without it
    *.obj                     with --exact: SmartHeap, and one function of Miles, cut out of your heroes4.exe. Neither is free, and this
                              repository has no part of them. cmake/stand-ins/ says where they lie and what they refer to
"""
from __future__ import annotations

import argparse
import hashlib
import re
import struct
import sys
from collections import defaultdict
from pathlib import Path

from heroes4 import coff, resources, tsv
from heroes4.pe import Pe
from heroes4.project import ROOT, SPEC

SCRIPT = ROOT / "src/game/heroes4.rc"
GROUPS = {"ICON": resources.GROUP_ICON, "CURSOR": resources.GROUP_CURSOR}


def pictures(image: Pe) -> dict[str, bytes]:
    """The files that the resource script names, out of the executable."""
    theirs, found = resources.of_image(image), {}
    for name, statement, file in re.findall(r'^(\d+) (ICON|CURSOR) "(.+)"$', SCRIPT.read_text(), re.M):
        group = next((resource for resource in theirs if (resource.kind, resource.name) == (GROUPS[statement], int(name))), None)
        if group is None:
            raise SystemExit(f"{image.path} has no {statement.lower()} {name}: is it heroes4.exe?")
        found[file] = resources.picture_file(theirs, group)
    return found


def grey_picture(width: int, height: int, bits: int) -> bytes:
    """A bitmap of an icon or a cursor, one color all over. The mask behind it says that all of it is visible."""
    palette = b"\x80\x80\x80\0" * (1 << bits if bits <= 8 else 0)
    row, mask = (width * bits + 31) // 32 * 4, (width + 31) // 32 * 4
    header = struct.pack("<IiiHHIIiiII", 40, width, 2 * height, 1, bits, 0, (row + mask) * height, 0, 0, 0, 0)
    return header + palette + (b"\0" if palette else b"\x80") * (row * height) + bytes(mask * height)


def grey_pictures() -> dict[str, bytes]:
    files = defaultdict(list)
    for row in tsv.read(ROOT / "cmake/pictures.tsv"):
        files[row["file"]].append(row)
    found = {}
    for file, rows in files.items():
        cursor, entries, bodies, at = rows[0]["kind"] == "cursor", b"", b"", 6 + 16 * len(rows)
        for row in rows:
            width, height, bits = int(row["width"]), int(row["height"]), int(row["bits"])
            body = grey_picture(width, height, bits)
            first, second = (int(row["hot_x"]), int(row["hot_y"])) if cursor else (1, bits)
            entries += struct.pack("<BBBBHHII", width & 0xFF, height & 0xFF, 0, 0, first, second, len(body), at + len(bodies))
            bodies += body
        found[file] = struct.pack("<HHH", 0, 2 if cursor else 1, len(rows)) + entries + bodies
    return found


def cut_out(image: Pe) -> dict[str, bytes]:
    """The objects of cmake/stand-ins with the bytes of the executable."""
    found, tables = {}, {name: defaultdict(list) for name in ("sections", "symbols", "fixups")}
    for name, rows in tables.items():
        for row in tsv.read(ROOT / f"cmake/stand-ins/{name}.tsv"):
            rows[row["object"]].append(row)
    for name, rows in tables["sections"].items():
        symbols = [coff.Symbol(row["name"], int(row["value"]), int(row["section"]), int(row["type"]), int(row["storage"]), b"" if row["aux"] == "-" else bytes.fromhex(row["aux"]))
                   for row in tables["symbols"][name]]
        sections = []
        for row in rows:
            size = int(row["size"])
            # A function that LINK dropped has no place in the executable, and no code here.
            data = b"" if row["name"] == ".bss" else b"\xCC" * size if row["start"] == "-" else image.read(int(row["start"], 16), size)
            sections.append(coff.Section(row["name"], int(row["flags"], 16), bytearray(data), size))
        for row in tables["fixups"][name]:
            section, offset = sections[int(row["section"]) - 1], int(row["offset"])
            struct.pack_into("<I", section.data, offset, int(row["value"]))
            section.relocations.append(coff.Relocation(offset, symbols[int(row["symbol"])], int(row["kind"])))
        found[f"{name}.obj"] = coff.Coff(sections, symbols).write()
    return found


def write(executable: Path | None, exact: bool, out: Path) -> None:
    if exact and executable is None:
        raise SystemExit("--exact needs your heroes4.exe")
    image = Pe(executable) if executable else None
    if exact and hashlib.sha256(image.data).hexdigest() != SPEC["inputs"]["retail"]["sha256"]:
        raise SystemExit(f"{executable} is not heroes4.exe of the English Complete 3.0 of GOG (SHA-256 {SPEC['inputs']['retail']['sha256']})")
    files = pictures(image) if image else grey_pictures()
    out.mkdir(parents=True, exist_ok=True)
    for name, data in (files | cut_out(image) if exact else files).items():
        (out / name).write_bytes(data)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("executable", type=Path, nargs="?", metavar="heroes4.exe")
    parser.add_argument("--out", type=Path, default=ROOT / "retail", help="default: retail/ in the root of the source")
    parser.add_argument("--exact", action="store_true")
    args = parser.parse_args()
    write(args.executable, args.exact, args.out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
