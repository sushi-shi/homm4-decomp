"""homm4.compile.cc - compile one unit of config/units.toml with its own Visual C++.

    source + the headers it reaches --cl under Wine--> build/objdiff/base/<unit>.obj
                                                       <unit>.obj.d     for ninja
                                                       <unit>.obj.key   what it was made from

A unit with /Yu reads the precompiled header that the unit with /Yc and the same /Fp writes beside its object.

A unit of config/exact/names-in-front.tsv is compiled by a copy of the compiler that counts so many names more in front of the unit's own
(homm4.core.names_in_front). `homm4 names-in-front` makes the table.

With --debug the flags are those of the debug build whose linker map we have, and the object goes to
build/debug/. Only `homm4 sema shape` reads it.

VC6 orders the functions of an object by heap addresses, which move with the
length of every path it is given, and writes the source's path and the time
into the names of unnamed namespaces. So it sees fixed paths, C:\\Work\\game\\x.cpp
and C:\\Work\\game\\x.h (links of the Wine prefix), and a clock that stands still.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import struct
from functools import cache
from pathlib import Path

from homm4.core import image, names_in_front, tables, tsv, wine
from homm4.core.project import ROOT, directx, fetched_includes, find_ci, includes, sources, toolchain, toolchain_includes

BASE = ROOT / image.path("build/objdiff/base")
DEBUG = ROOT / image.path("build/debug")
TIMES = ROOT / image.path("config/retail/source-times.tsv")
IN_FRONT = ROOT / image.path("config/exact") / names_in_front.TABLE
#: The copies of the compilers that count more names, by the number.
TOLD = ROOT / "build/told"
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


def project_texts(source: Path) -> dict[Path, str]:
    """Clang needs the VC6 adaptations in both the editor's own headers and the game's."""
    return {path: path.read_text("latin-1") for path in (source, *headers(source))
            if path.is_relative_to(ROOT / "src") or path.is_relative_to(ROOT / "include")}


def clock(unit: str) -> int:
    """The second at which the unit was compiled, where an unnamed namespace proves it."""
    return next((int(row["second"]) for row in tables.rows(TIMES) if row["unit"] == unit), CLOCK)


def key(unit: str, files: list[Path], command: list[str], second: int) -> str:
    """Everything that decides the object, as text."""
    lines = [f"tool {hashlib.sha256(Path(__file__).read_bytes()).hexdigest()}", f"command {' '.join(command)}",
             f"clock {second}", *(f"{hashlib.sha256(p.read_bytes()).hexdigest()} {p.relative_to(ROOT)}" for p in files)]
    return "\n".join(lines) + "\n"


@cache
def names_more(unit: str) -> int:
    """So many names more the compiler counts in front of the unit."""
    return names_in_front.read(IN_FRONT).get(unit, 0)


def program(compiler: str, more: int = 0) -> Path:
    stock = find_ci(toolchain(compiler) / "bin", "cl.exe")
    return names_in_front.compiler(stock.parent, TOLD / compiler, more) if more else stock


def search(compiler: str) -> str:
    """INCLUDE: the DirectX SDK in front of Visual C++, as the SDK's own dxsetenv.bat has it. The game's headers are not in it: they
    stand beside the sources, where `#include "x.h"` looks first."""
    folders = [folder for folder in includes() if folder not in wine.GAME_FOLDERS]
    more = [toolchain(compiler) / folder for folder in toolchain_includes(compiler)]
    if more:        # a compiler with MFC
        more += fetched_includes().values()
    return ";".join(map(wine.drive, [*folders, directx() / "include", toolchain(compiler) / "include", *more]))


def inputs(unit: str) -> list[Path]:
    path = sources()[unit].path
    return [path, *headers(path)]


def flags_of(unit: str, debug: bool = False) -> list[str]:
    row = sources()[unit]
    return [*(row.debug_flags if debug else row.flags), "/Zd"]


def header_of(flags: list[str], option: str) -> Path | None:
    """The precompiled header that a compile with these flags reads (`/Yu`) or writes (`/Yc`)."""
    if not any(flag.startswith(option) for flag in flags):
        return None
    return BASE / next(flag[3:] for flag in flags if flag.startswith("/Fp"))


def maker(header: Path) -> str:
    """The unit that writes a precompiled header."""
    return next(unit for unit in sources() if header_of(flags_of(unit), "/Yc") == header)


def wanted(unit: str, flags: list[str] | None = None) -> str:
    """The key of the unit's object as the sources stand; with other flags that of an object for a trial, which is told no names in front."""
    compiler, more = sources()[unit].compiler, names_more(unit) if flags is None else 0
    flags = flags or flags_of(unit)
    fetched = image.pin().get("headers", {}).get("sha256", "")
    in_front = [f"{more} names more by {hashlib.sha256(Path(names_in_front.__file__).read_bytes()).hexdigest()}"] if more else []
    return key(unit, inputs(unit), [str(program(compiler)), *in_front, *flags, f"INCLUDE={search(compiler)}", fetched,
                                    wine.drive(sources()[unit].path)], clock(unit))


def compile_to(out: Path, unit: str, flags: list[str], cl: Path | None = None, more: int = 0, **extra: str) -> list[str]:
    """Compile a unit to `out`, without a time stamp, and return the warnings. `cl` is the CL of a copied toolchain, `more` what the compiler
    counts in front: names_more(unit) for the object that the build would make."""
    row = sources()[unit]
    wine.gather()
    if (header := header_of(flags, "/Yu")) and out.parent != BASE:
        # The compiler gets the same short path in every folder.
        (out.parent / header.name).unlink(missing_ok=True)
        (out.parent / header.name).symlink_to(header)
    out.unlink(missing_ok=True)
    code, text = wine.run([str(cl or program(row.compiler, more)), *flags, f"/Fo{out.name}", wine.drive(row.path)],
                          cwd=out.parent, outputs=[out], clock=clock(unit), INCLUDE=search(row.compiler), **extra)
    if code:
        out.unlink(missing_ok=True)
        raise SystemExit(f"[cc] {unit}:\n{text}")
    data = bytearray(out.read_bytes())
    struct.pack_into("<I", data, 4, 0)          # the time stamp
    out.write_bytes(data)
    return [line for line in text.splitlines() if line != row.path.name and " will automatically link with " not in line]


def compile_unit(unit: str, debug: bool) -> bool:
    """Bring the unit's object up to date; whether its bytes changed."""
    folder, flags = DEBUG if debug else BASE, flags_of(unit, debug)
    out, record = folder / f"{unit}.obj", folder / f"{unit}.obj.key"
    now = wanted(unit, flags if debug else None)
    if header := header_of(flags, "/Yu"):
        compile_unit(maker(header), debug)
    folder.mkdir(parents=True, exist_ok=True)
    (folder / f"{unit}.obj.d").write_text(f"{out.relative_to(ROOT)}: "
                                          + " ".join(str(path.relative_to(ROOT)) for path in inputs(unit)) + "\n")
    written = [out, record, *filter(None, [header_of(flags, "/Yc")])]
    if all(path.is_file() for path in written) and record.read_text() == now:
        return False
    fresh = folder / f".{unit}.{os.getpid()}.obj"
    warnings = compile_to(fresh, unit, flags, more=0 if debug else names_more(unit))
    data = fresh.read_bytes()
    fresh.unlink()
    changed = tsv.write_if_changed(out, data)
    record.write_text(now)
    if warnings:
        print("\n".join(warnings))
    return changed


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 cc", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit")
    parser.add_argument("--debug", action="store_true", help="with the flags of the debug build")
    parser.add_argument("--names-in-front", type=int, default=0, metavar="N",
                        help="what the table says: ninja compiles a unit again when it says something else")
    args = parser.parse_args(argv)
    if args.unit not in sources():
        raise SystemExit(f"[cc] {image.path('config/units.toml')} has no unit {args.unit}")
    if args.names_in_front not in (0, names_more(args.unit)):
        raise SystemExit(f"[cc] {args.unit}: {IN_FRONT.relative_to(ROOT)} says {names_more(args.unit)} names more, not {args.names_in_front}")
    compile_unit(args.unit, args.debug)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
