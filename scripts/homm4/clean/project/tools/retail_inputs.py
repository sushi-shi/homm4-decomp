#!/usr/bin/env python3
"""Write what the build needs beside the sources.

    retail_inputs.py [heroes4.exe] [--out FOLDER] [--exact]
    retail_inputs.py --editor campaign_editor.exe [--out FOLDER]
    retail_inputs.py --identify FILE                    say which program it is: game or editor

    heroes4.ico, hand.cur     the pictures of src/game/heroes4.rc: those of your heroes4.exe, or grey ones without it
    campaign_editor/          the same for the campaign editor, in res/, and Objective Toolkit and its Foundation Library, which only
                              the original has (heroes4/cut.py). They come out of your campaign_editor.exe, and nothing can replace them

--exact: only from heroes4.exe of the English Complete 3.0 of GOG, which the exact build is compared with. The campaign editor can only
be that one, since tables say where in it the libraries stand.
"""
from __future__ import annotations

import argparse
import hashlib
import struct
import sys
from collections import defaultdict
from pathlib import Path

from heroes4 import cut, resources, tsv
from heroes4.pe import Pe
from heroes4.project import ROOT, SPEC

SCRIPT = ROOT / "src/game/heroes4.rc"
EDITOR = "campaign_editor"
EDITOR_SCRIPTS = (ROOT / f"src/{EDITOR}/{EDITOR}.rc", *sorted((ROOT / "vendor/objective-toolkit/resources").glob("*.rc")))
#: Of the resources of the two programs only the editor's have a type library.
TYPE_LIBRARY = "TYPELIB"


def is_original(image: Pe, program: str) -> bool:
    return hashlib.sha256(image.data).hexdigest() == SPEC["inputs"][program]["sha256"]


def identified(path: Path) -> str:
    """`game` or `editor`. The game may be another version, whose pictures are as good."""
    try:
        image = Pe(path)
        kinds = {resource.kind for resource in resources.of_image(image)}
    except (ValueError, IndexError, StopIteration, struct.error):
        raise SystemExit(f"{path} is no program for Windows") from None
    return "editor" if TYPE_LIBRARY in kinds else "game"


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


def write(executable: Path | None, exact: bool, out: Path) -> None:
    if exact and executable is None:
        raise SystemExit("--exact needs your heroes4.exe")
    image = Pe(executable) if executable else None
    if exact and not is_original(image, "retail"):
        raise SystemExit(f"{executable} is not heroes4.exe of the English Complete 3.0 of GOG (SHA-256 {SPEC['inputs']['retail']['sha256']})")
    files = resources.script_files(SCRIPT, resources.of_image(image)) if image else grey_pictures()
    out.mkdir(parents=True, exist_ok=True)
    for name, data in files.items():
        (out / name).write_bytes(data)


def write_editor(executable: Path, out: Path) -> None:
    """The files of the campaign editor, and behind them a list of their names, by which the build knows that all are there."""
    image, out = Pe(executable), out / EDITOR
    if not is_original(image, "editor"):
        raise SystemExit(f"{executable} is not campaign_editor.exe of the English Complete 3.0 of GOG (SHA-256 {SPEC['inputs']['editor']['sha256']}).\n"
                         "The campaign editor needs that one: Objective Toolkit is cut out of it by tables of places.")
    names, theirs = cut.write(ROOT / f"cmake/{EDITOR}", image, out), resources.of_image(image)
    for script in EDITOR_SCRIPTS:
        for name, data in resources.script_files(script, theirs).items():
            (out / name).parent.mkdir(exist_ok=True)
            (out / name).write_bytes(data)
            names.append(name.as_posix())
    (out / "taken.txt").write_text("\n".join(names) + "\n")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("executable", type=Path, nargs="?", metavar="heroes4.exe")
    parser.add_argument("--out", type=Path, default=ROOT / "retail", help="default: retail/ in the root of the source")
    parser.add_argument("--exact", action="store_true")
    parser.add_argument("--editor", type=Path, metavar="campaign_editor.exe")
    parser.add_argument("--identify", type=Path, metavar="FILE")
    args = parser.parse_args()
    if args.identify:
        print(identified(args.identify))
    elif args.editor:
        write_editor(args.editor, args.out)
    else:
        write(args.executable, args.exact, args.out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
