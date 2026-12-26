"""homm4.clean.verify - that the source branch gives the same program: its exact build beside ours.

    build/clean --CMake, Ninja--> build/clean-exact/    every object against build/objdiff/base/, heroes4.exe against build/link/

What LINK does not see is left out: the line numbers and the marks of functions that only our objects have (/Zd), the time in the header,
and the numbers of the compiler's labels, which count every name in the headers.
"""
from __future__ import annotations

import os
import re
import subprocess
from collections import Counter
from pathlib import Path

from homm4.build import link
from homm4.clean.source import OUT
from homm4.compile import cc
from homm4.core import coff, tables
from homm4.core.project import ROOT, directx, toolchain, trees

BUILD = ROOT / "build/clean-exact"
#: As many compilers as a shared machine allows.
JOBS = 6
LABEL = re.compile(r"^(\$[A-Z]+)\d+$")
DEBUG = (coff.FILE, coff.FUNCTION)


def compile_tree() -> None:
    settings = {"HOMM4_EXACT": "ON", "HOMM4_GAME_EXE": ROOT / "build/orig/heroes4.exe", "HOMM4_MSVC_DIR": toolchain("msvc6-sp5"), "HOMM4_DIRECTX_DIR": directx(),
                "HOMM4_MSVC_SP3_DIR": toolchain("msvc6-sp3"), "HOMM4_MSVCRT": trees() / "runtime/MSVCRT.DLL",
                "HOMM4_FAKETIME_LIB": os.environ["HOMM4_FAKETIME_LIB"]}
    for command in (["cmake", "-S", str(OUT), "-B", str(BUILD), "-G", "Ninja", *(f"-D{name}={value}" for name, value in settings.items())],
                    ["cmake", "--build", str(BUILD), "-j", str(JOBS)]):
        if subprocess.run(command, check=False).returncode:
            raise SystemExit(f"[clean] {' '.join(command[:3])} ... failed")


def contents(path: Path) -> tuple[list[tuple], list[tuple]]:
    """(sections with their relocations, names in the order of the file)."""
    object_, homes = coff.Coff.read(path), {}
    sections = object_.sections

    def section_name(symbol: coff.Symbol) -> bool:
        return symbol.section > 0 and symbol.name == sections[symbol.section - 1].name

    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.storage in (coff.EXTERNAL, coff.STATIC) and not section_name(symbol) and not LABEL.match(symbol.name):
            homes.setdefault(symbol.section, symbol.name)

    def name(symbol: coff.Symbol) -> tuple:
        if match := LABEL.match(symbol.name):
            return match[1], homes.get(symbol.section), symbol.value
        return (symbol.name, homes.get(symbol.section), symbol.value) if section_name(symbol) else (symbol.name,)

    return ([(homes.get(number), section.name, section.flags, section.size, section.data,
              tuple((fixup.offset, fixup.kind, name(fixup.symbol)) for fixup in section.relocations))
             for number, section in enumerate(sections, 1)],
            [(*name(symbol), symbol.section, symbol.value, symbol.type, symbol.storage) for symbol in object_.symbols
             if symbol.storage not in DEBUG and not LABEL.match(symbol.name)])


def compared(ours: Path, theirs: Path) -> str:
    (sections, names), (other_sections, other_names) = contents(ours), contents(theirs)
    if sections == other_sections:
        return "the same" if names == other_names else "the names in another order" if Counter(names) == Counter(other_names) else "other names"
    return "the sections in another order" if Counter(sections) == Counter(other_sections) else "other code or data"


def run() -> int:
    if old := link.stale():
        print(f"[clean] {len(old)} of our objects are older than their sources, `homm4 build` first: {' '.join(old[:8])}")
        return 1
    compile_tree()
    made = {path.name.split(".")[0]: path for path in BUILD.rglob("*.obj") if "CMakeFiles" in path.parts}
    found: dict[str, list[str]] = {}
    for unit in tables.game_units():
        found.setdefault(compared(cc.BASE / f"{unit}.obj", made[unit]) if unit in made else "no object", []).append(unit)
    for verdict, units in sorted(found.items()):
        print(f"[clean] {len(units)} of {len(tables.game_units())} objects: {verdict}" + ("" if verdict == "the same" else f": {' '.join(units[:12])}"))
    image = BUILD / "src/game/heroes4.exe"
    if not link.IMAGE.is_file() or link.IMAGE.stat().st_mtime < max((cc.BASE / f"{unit}.obj").stat().st_mtime for unit in tables.game_units()):
        print("[clean] heroes4.exe is not compared: `homm4 link` writes ours")
        return int(set(found) != {"the same"})
    same = image.read_bytes() == link.IMAGE.read_bytes()
    print("[clean] heroes4.exe is " + ("the same, byte for byte" if same else f"NOT the same: {image} and {link.IMAGE}"))
    return int(set(found) != {"the same"} or not same)
