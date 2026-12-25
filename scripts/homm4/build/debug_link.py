"""homm4 link --debug - link our debug objects as the debug build of October 2002 was linked, for the sake of the map.

    the debug objects, in the order of config/symbols/units.tsv, then the units that 2002 lacks --+
    the libraries, in the order of the original map ----------------------------------------------+--LINK 6.00--> build/link/debug.map

    homm4 link --debug [FOLDER]     FOLDER: where the objects come from that this checkout has not compiled

A checkout compiles debug objects only for the units that it works on:

    build/debug/UNIT.obj of this checkout, if every file it was made from is unchanged since --yes--> that one
                                                                                             --no---> the one of FOLDER

FOLDER is build/debug of the checkout that has the main branch, where `homm4 debug-map --renew` brings all of them up to date. If no
checkout beside this one has it, this one stands alone and has only its own objects.

Only the map counts: `homm4 debug-map` compares it with the original one. The program does not run. SmartHeap, Bink and Miles are those
of Complete, and LINK leaves out what nobody has written (/FORCE).

The options follow from the original map. FIXUPS lines: /MAPINFO:FIXUPS. An empty .edata: /DEBUG, which also keeps the functions that
nobody calls. No room behind the functions and no jump table in front of them: /INCREMENTAL:NO. LIBCMT stands in it beside LIBCMTD,
because zlib is no debug build; so it does here. One thing is not explained: the original keeps .idata as a section of its own, and
ours stands in .rdata.
"""
from __future__ import annotations

import hashlib
import re
import subprocess
from collections import Counter
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.build import vendor
from homm4.compile import cc
from homm4.core import coff, tables, tsv, wine
from homm4.core.project import ROOT, SPEC, find_ci, sources, toolchain

FOLDER = ROOT / "build/link"
MAP = FOLDER / "debug.map"
OPTIONS = ("/NOLOGO", "/SUBSYSTEM:WINDOWS", "/MACHINE:IX86", "/DEBUG", "/PDB:NONE", "/INCREMENTAL:NO", "/FORCE", "/MAPINFO:FIXUPS")
LIBRARIES = ("zlib", "kernel32", "user32", "gdi32", "winspool", "comdlg32", "advapi32", "shell32", "ole32", "oleaut32", "uuid", "ddraw",
             "winmm", "dsound", "dxguid", "binkw32", "mss32", "version", "wsock32", "haw32m")
#: 28 October 2002, 07:42:37: the stamp of the original map.
CLOCK = 0x3DBCEA6D


#: The object of each unit in the last link, and what it was then.
OBJECTS = FOLDER / "debug-objects.tsv"
MAIN = "refs/heads/decomp-complete-3.0"


class Choice(NamedTuple):
    """The object that stands for a unit."""
    unit: str
    path: str
    stamp: str


@cache
def main_checkout() -> Path:
    """The checkout that has the main branch, or this one."""
    text = subprocess.run(["git", "-C", str(ROOT), "worktree", "list", "--porcelain"], capture_output=True, text=True, check=True).stdout
    for block in text.split("\n\n"):
        lines = block.splitlines()
        if f"branch {MAIN}" in lines:
            return Path(lines[0].removeprefix("worktree "))
    return ROOT


def common_folder() -> Path:
    """The debug objects of the main branch, for all checkouts."""
    return (main_checkout() / cc.DEBUG.relative_to(ROOT)).resolve()


@cache
def digest(name: str) -> str:
    path = ROOT / name
    return hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else ""


def changed(folder: Path, unit: str) -> set[str] | None:
    """The files that the object was made from and that are others in this checkout; None: there is no object, or nobody knows."""
    record = folder / f"{unit}.obj.key"
    if not record.is_file() or not (folder / f"{unit}.obj").is_file():
        return None
    files = [line.split(" ", 1) for line in record.read_text().splitlines() if not line.startswith(("tool ", "command ", "clock "))]
    return {name for sum_, name in files if digest(name) != sum_}


def current(folder: Path, unit: str) -> bool:
    """Whether the files that the object was made from are those of this checkout."""
    return changed(folder, unit) == set()


def nearest(unit: str) -> tuple[Path, set[str]] | None:
    """The object that fits the sources of this checkout best, its own or that of the main branch, and the files that are others now."""
    own, shared = (changed(folder, unit) for folder in (cc.DEBUG, common_folder()))
    if own is None and shared is None:
        return None
    mine = shared is None or own is not None and len(own) <= len(shared)
    return (cc.DEBUG if mine else common_folder()) / f"{unit}.obj", own if mine else shared


def choose(common: Path | None = None) -> list[Choice]:
    """An object for each unit that has one."""
    common = (common or common_folder()).resolve()
    found, old, own = [], [], 0
    for unit in sources():
        ours, shared = cc.DEBUG / f"{unit}.obj", common / f"{unit}.obj"
        if common != cc.DEBUG and ours.is_file() and current(cc.DEBUG, unit):
            object_, own = ours, own + 1
        elif shared.is_file():
            object_ = shared
            if not current(common, unit):
                old.append(unit)
        else:
            continue
        state = object_.stat()
        found.append(Choice(unit, str(object_), f"{state.st_size}-{state.st_mtime_ns}"))
    print(f"[link] {own} debug objects of this checkout, {len(found) - own} of {common}")
    if old:
        print(f"[link] {len(old)} of them were made from other sources than this checkout has: {' '.join(old[:12])}{' ...' * (len(old) > 12)}")
    return found


def linked() -> list[Choice]:
    """The objects of the last link."""
    return [Choice(**row) for row in tsv.read(OBJECTS)] if OBJECTS.is_file() and MAP.is_file() else []


def run(common: Path | None = None, chosen: list[Choice] | None = None) -> int:
    chosen = chosen or choose(common)
    have = {choice.unit: Path(choice.path) for choice in chosen}
    there = [(unit, library) for unit, library, _ in tables.debug_units()]
    zlib = [unit for unit, library in there if library == "zlib" and unit in have]
    first = [unit for unit, library in there if library != "zlib" and unit in have]
    later = [unit for unit in sources() if unit in have and unit not in {*first, *zlib}]
    print(f"[link] {len(first)} debug objects in the order of the map, {len(later)} behind them that the map lacks")
    if absent := sorted(set(sources()) - set(have)):
        print(f"[link] {len(absent)} units have no debug object (`homm4 cc --debug UNIT`): {' '.join(absent[:12])}")
    FOLDER.mkdir(parents=True, exist_ok=True)
    made = {"zlib", *vendor.libraries(FOLDER)}
    coff.archive(FOLDER / "zlib.lib", [(f"{unit}.obj", have[unit].read_bytes()) for unit in zlib])
    tree = toolchain(SPEC["toolchain"]["default"])
    libraries = [f"{name}.lib" if name in made else find_ci(tree / "lib", f"{name}.lib").name for name in LIBRARIES]
    lines = [*OPTIONS, "/OUT:debug.exe", f"/MAP:{MAP.name}", *(wine.windows(have[unit]) for unit in [*first, *later]), *libraries]
    (FOLDER / "debug.rsp").write_text("\n".join(lines) + "\n")
    MAP.unlink(missing_ok=True)
    code, text = wine.run([str(find_ci(tree / "bin", "link.exe")), "@debug.rsp"], cwd=FOLDER, outputs=[MAP],
                          clock=CLOCK, native=True, LIB=wine.windows(tree / "lib"))
    (FOLDER / "debug.log").write_text(text + "\n")
    count = Counter(re.findall(r"LNK\d+", text))
    print(f"[link] {MAP.relative_to(ROOT)}: {count['LNK2001']} unresolved, {count['LNK4006']} defined twice: build/link/debug.log")
    if code:
        print("\n".join(line for line in text.splitlines() if "fatal" in line))
    (FOLDER / "debug.exe").unlink(missing_ok=True)
    tsv.write(OBJECTS, Choice._fields, chosen)
    return code
