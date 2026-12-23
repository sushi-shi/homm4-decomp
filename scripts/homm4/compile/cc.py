"""homm4.compile.cc - compile one unit of config/units.toml with its own Visual C++.

    source + the headers it reaches --cl under Wine--> build/objdiff/base/<unit>.obj
                                                       <unit>.obj.d     for ninja
                                                       <unit>.obj.key   what it was made from

With --debug the flags are those of the debug build whose linker map we have, and the object goes to
build/debug/. Only `homm4 sema shape` reads it.

VC6 orders the functions of an object by heap addresses, which move with the
length of every path it is given, and writes the source's path and the time
into the names of unnamed namespaces. So it sees fixed paths, C:\\Work\\game\\x.cpp
(links of the Wine prefix, made by `homm4 init`), and a clock that stands still.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import struct
from functools import cache
from pathlib import Path

from homm4.core import tsv, wine
from homm4.core.project import ROOT, find_ci, includes, sources, toolchain

BASE = ROOT / "build/objdiff/base"
DEBUG = ROOT / "build/debug"
TIMES = ROOT / "config/retail/source-times.tsv"
#: The clock for a source whose own second is not known: 2002-12-24 00:00:00 UTC.
CLOCK = 1040688000
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.M)


@cache
def entries(directory: Path) -> dict[str, Path]:
    """The files of a directory by lower-case name: includes differ from files in case."""
    return {path.name.lower(): path for path in directory.iterdir()} if directory.is_dir() else {}


def headers(source: Path) -> list[Path]:
    """The project's headers that a source can reach. `#if` is ignored: too
    many headers cost a compile, a missing one a wrong object."""
    found, open_ = set(), [source]
    while open_:
        file = open_.pop()
        for name in INCLUDE.findall(file.read_text("latin-1")):
            *folders, leaf = name.replace("\\", "/").split("/")
            for root in (file.parent, *includes()):
                header = entries(root.joinpath(*folders)).get(leaf.lower())
                if header is not None:
                    if header not in found:
                        found.add(header)
                        open_.append(header)
                    break
    return sorted(found)


def clock(unit: str) -> int:
    """The second at which the unit was compiled, where an unnamed namespace proves it."""
    return next((int(row["second"]) for row in tsv.read(TIMES) if row["unit"] == unit), CLOCK)


def key(unit: str, inputs: list[Path], command: list[str], second: int) -> str:
    """Everything that decides the object, as text."""
    lines = [f"tool {hashlib.sha256(Path(__file__).read_bytes()).hexdigest()}", f"command {' '.join(command)}",
             f"clock {second}", *(f"{hashlib.sha256(p.read_bytes()).hexdigest()} {p.relative_to(ROOT)}" for p in inputs)]
    return "\n".join(lines) + "\n"


def compile_unit(unit: str, debug: bool) -> bool:
    """Bring the unit's object up to date; whether its bytes changed."""
    row = sources()[unit]
    folder, flags = (DEBUG, [*row.debug_flags, "/Zd"]) if debug else (BASE, [*row.flags, "/Zd"])
    tree, second = toolchain(row.compiler), clock(unit)
    out, record = folder / f"{unit}.obj", folder / f"{unit}.obj.key"
    inputs = [row.path, *headers(row.path)]
    program = str(find_ci(tree / "bin", "cl.exe"))
    # The original headers stood beside the sources and so came first: the game has a signal.h, as the C library does.
    search = ";".join(map(wine.drive, [*includes(), tree / "include"]))
    command = [program, *flags, f"INCLUDE={search}", wine.drive(row.path)]
    wanted = key(unit, inputs, command, second)
    folder.mkdir(parents=True, exist_ok=True)
    (folder / f"{unit}.obj.d").write_text(f"{out.relative_to(ROOT)}: "
                                          + " ".join(str(path.relative_to(ROOT)) for path in inputs) + "\n")
    if out.is_file() and record.is_file() and record.read_text() == wanted:
        return False
    fresh = folder / f".{unit}.{os.getpid()}.obj"
    fresh.unlink(missing_ok=True)
    try:
        code, text = wine.run([program, *flags, f"/Fo{fresh.name}", wine.drive(row.path)],
                              cwd=folder, outputs=[fresh], clock=second, INCLUDE=search)
        if code:
            raise SystemExit(f"[cc] {unit}:\n{text}")
        warnings = [line for line in text.splitlines() if line != row.path.name]
        data = bytearray(fresh.read_bytes())
    finally:
        fresh.unlink(missing_ok=True)
    struct.pack_into("<I", data, 4, 0)          # the time stamp
    changed = tsv.write_if_changed(out, bytes(data))
    record.write_text(wanted)
    if warnings:
        print("\n".join(warnings))
    return changed


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 cc", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit")
    parser.add_argument("--debug", action="store_true", help="with the flags of the debug build")
    args = parser.parse_args(argv)
    if args.unit not in sources():
        raise SystemExit(f"[cc] config/units.toml has no unit {args.unit}")
    compile_unit(args.unit, args.debug)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
