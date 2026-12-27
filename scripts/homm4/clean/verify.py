"""homm4.clean.verify - that the source branch gives the same program: its exact build beside ours.

    build/clean --CMake, Ninja--> build/clean-exact/    every object against build/objdiff/base/, heroes4.exe against build/link/exact/,
                                                        and then the branch's own comparison with the original
    build/clean --CMake, Ninja--> build/clean-usual/    --usual: the build of a reader without options, which only has to link

What LINK does not see is left out: the line numbers and the marks of functions that only our objects have (/Zd), the time in the header,
and the numbers of the compiler's labels, which count every name in the headers.
"""
from __future__ import annotations

import hashlib
import os
import re
import subprocess
from collections import Counter
from pathlib import Path

from homm4.build import exact, link
from homm4.clean import exact_lines
from homm4.clean.source import OUT
from homm4.compile import cc
from homm4.core import coff, tables
from homm4.core.project import ROOT, directx, toolchain, trees

BUILD = ROOT / "build/clean-exact"
USUAL = ROOT / "build/clean-usual"
GAME = "Heroes4"                        # the target of the program, without the comparison behind it
#: As many compilers as a shared machine allows.
JOBS = 6
LABEL = re.compile(r"^(\$[A-Z]+)\d+$")
DEBUG = (coff.FILE, coff.FUNCTION)


def compile_tree(build: Path, target: str | None, **more: object) -> None:
    settings = {"HOMM4_GAME_EXE": ROOT / "build/orig/heroes4.exe", "HOMM4_MSVC_DIR": toolchain("msvc6-sp5"), "HOMM4_DIRECTX_DIR": directx(), **more}
    for command in (["cmake", "-S", str(OUT), "-B", str(build), "-G", "Ninja", *(f"-D{name}={value}" for name, value in settings.items())],
                    ["cmake", "--build", str(build), "-j", str(JOBS), *(["--target", target] if target else [])]):
        # The usual build runs in the prefix that the environment names. Ours is in its build folder, never the one of the home folder.
        if subprocess.run(command, check=False, env={**os.environ, "WINEPREFIX": str(build / "wineprefix")}).returncode:
            raise SystemExit(f"[clean] {' '.join(command[:3])} ... failed")


def usual() -> int:
    """The build without options, as the README has it: the stock LINK and nothing told. Its program is another one than the original,
    since it has two files of ours for SmartHeap and Miles; it has to link."""
    compile_tree(USUAL, None)
    image = USUAL / "src/game/heroes4.exe"
    print(f"[clean] the usual build: {image.relative_to(ROOT)}, {image.stat().st_size:,} bytes; no folder {USUAL.name}/src/game/exact-link: "
          f"{not (image.parent / 'exact-link').exists()}")
    return 0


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


def run(measure: set[str] | None = None) -> int:
    """`measure`: the tree has no empty lines, and these files would have some. Then the units whose objects differ say which files
    need them (config/exact/clean-lines.tsv)."""
    if old := link.stale():
        print(f"[clean] {len(old)} of our objects are older than their sources, `homm4 build` first: {' '.join(old[:8])}")
        return 1
    compile_tree(BUILD, GAME, HOMM4_EXACT="ON", HOMM4_MSVC_SP3_DIR=toolchain("msvc6-sp3"), HOMM4_MSVC5_DIR=toolchain("msvc5.0-rtm"),
                 HOMM4_MSVCRT=trees() / "runtime/MSVCRT.DLL",
                 HOMM4_FAKETIME_LIB=os.environ["HOMM4_FAKETIME_LIB"])
    made = {path.name.split(".")[0]: path for path in BUILD.rglob("*.obj") if "CMakeFiles" in path.parts}
    found: dict[str, list[str]] = {}
    for unit in tables.game_units():
        found.setdefault(compared(cc.BASE / f"{unit}.obj", made[unit]) if unit in made else "no object", []).append(unit)
    for verdict, units in sorted(found.items()):
        print(f"[clean] {len(units)} of {len(tables.game_units())} objects: {verdict}" + ("" if verdict == "the same" else f": {' '.join(units[:12])}"))
    if measure is not None:
        differ = sorted(unit for verdict, units in found.items() if verdict != "the same" for unit in units)
        exact_lines.measured(differ, measure)
        rows = len(exact_lines.needed())
        print(f"[clean] {exact_lines.NEEDED.relative_to(ROOT)}: {rows} of {len(measure)} files need their lines"
              + (": `homm4 clean --verify` once more, with them" if rows else ", and the tree of `homm4 clean` is this one from now on"))
        if rows:
            return 1
    image, ours = BUILD / "src/game/heroes4.exe", exact.FOLDER / "heroes4.exe"
    if not ours.is_file() or ours.stat().st_mtime < max((cc.BASE / f"{unit}.obj").stat().st_mtime for unit in tables.game_units()):
        print("[clean] heroes4.exe is not compared: `homm4 link --exact` writes ours")
        return int(set(found) != {"the same"})
    same = image.read_bytes() == ours.read_bytes()
    print(f"[clean] heroes4.exe, SHA-256 {hashlib.sha256(image.read_bytes()).hexdigest()}, is "
          + ("the same as ours of the exact link, byte for byte" if same else f"NOT the same: {image} and {ours}"))
    # The end of the branch's own build: its comparison with the original, which writes GOG's file.
    holds = subprocess.run(["cmake", "--build", str(BUILD), "-j", str(JOBS)], check=False).returncode == 0
    print("[clean] the branch's comparison with the original " + ("holds" if holds else "FAILS"))
    return int(set(found) != {"the same"} or not same or not holds)
