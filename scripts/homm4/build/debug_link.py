"""homm4 link --debug - link our debug objects as the debug build of October 2002 was linked, for the sake of the map.

    build/debug/*.obj  in the order of config/symbols/units.tsv, then the units that 2002 lacks --+
    the libraries, in the order of the original map ----------------------------------------------+--LINK 6.00--> build/link/debug.map

    homm4 link --debug [FOLDER]     FOLDER: the debug objects of another checkout

Only the map counts: `homm4 debug-map` compares it with the original one. The program does not run. SmartHeap, Bink and Miles are those
of Complete, and LINK leaves out what nobody has written (/FORCE).

The options follow from the original map. FIXUPS lines: /MAPINFO:FIXUPS. An empty .edata: /DEBUG, which also keeps the functions that
nobody calls. No room behind the functions and no jump table in front of them: /INCREMENTAL:NO. LIBCMT stands in it beside LIBCMTD,
because zlib is no debug build; so it does here. One thing is not explained: the original keeps .idata as a section of its own, and
ours stands in .rdata.
"""
from __future__ import annotations

import re
from collections import Counter
from pathlib import Path

from homm4.build import vendor
from homm4.compile import cc
from homm4.core import coff, tables, wine
from homm4.core.project import ROOT, SPEC, find_ci, sources, toolchain

FOLDER = ROOT / "build/link"
MAP = FOLDER / "debug.map"
OPTIONS = ("/NOLOGO", "/SUBSYSTEM:WINDOWS", "/MACHINE:IX86", "/DEBUG", "/PDB:NONE", "/INCREMENTAL:NO", "/FORCE", "/MAPINFO:FIXUPS")
LIBRARIES = ("zlib", "kernel32", "user32", "gdi32", "winspool", "comdlg32", "advapi32", "shell32", "ole32", "oleaut32", "uuid", "ddraw",
             "winmm", "dsound", "dxguid", "binkw32", "mss32", "version", "wsock32", "haw32m")
#: 28 October 2002, 07:42:37: the stamp of the original map.
CLOCK = 0x3DBCEA6D


def run(folder: Path | None = None) -> int:
    folder = (folder or cc.DEBUG).resolve()
    have = {unit for unit in sources() if (folder / f"{unit}.obj").is_file()}
    there = [(unit, library) for unit, library, _ in tables.debug_units()]
    zlib = [unit for unit, library in there if library == "zlib" and unit in have]
    first = [unit for unit, library in there if library != "zlib" and unit in have]
    later = [unit for unit in sources() if unit in have and unit not in {*first, *zlib}]
    print(f"[link] {len(first)} debug objects in the order of the map, {len(later)} behind them that the map lacks")
    if absent := sorted(set(sources()) - have):
        print(f"[link] {len(absent)} units have no debug object (`homm4 cc --debug UNIT`): {' '.join(absent[:12])}")
    FOLDER.mkdir(parents=True, exist_ok=True)
    made = {"zlib", *vendor.libraries(FOLDER)}
    coff.archive(FOLDER / "zlib.lib", [(f"{unit}.obj", (folder / f"{unit}.obj").read_bytes()) for unit in zlib])
    tree = toolchain(SPEC["toolchain"]["default"])
    libraries = [f"{name}.lib" if name in made else find_ci(tree / "lib", f"{name}.lib").name for name in LIBRARIES]
    lines = [*OPTIONS, "/OUT:debug.exe", f"/MAP:{MAP.name}", *(wine.windows(folder / f"{unit}.obj") for unit in [*first, *later]), *libraries]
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
    (FOLDER / "debug.folder").write_text(f"{folder}\n")
    return code
