"""homm4.census.library_objects - which objects of which library stand behind a program's own code: `homm4 library-objects`.

    the program + the libraries of its row in config/project.toml  -->  config/retail/KEY/library-objects.tsv

A row is a stretch of .text that one object of a library fills with the sections of one name, as LINK laid them down:

    start     end       library     member       compiler  segment          functions  bytes  by_bytes
    0x2bbd7e  0x2bc3ab  NAFXCW.LIB  strex.obj    11/8569   .text$AFX_AUX    12         1581   12

`by_bytes` of the functions were found by their bytes alone, the others by their place (homm4.census.libraries). A row of the
library `-` is a stretch that no section of these libraries fits: code of another library, which library-zones.tsv names. A
section that stands alone between two such stretches has a library's bytes and is that other library's code; the counts keep
those apart.

It also holds every relocation of the placed sections against the program: a name that two sections use must stand at one
address. Where it does not, the bytes are those of the library, but the function is another one's copy: the toolkit compiles MFC's
status bar anew for a class of its own. Those rows are printed, and the names with one address are counted.

Prints the counts by library and compiler beside those of the program's Rich header; `--write` replaces the table.
"""
from __future__ import annotations

import argparse
import struct
from collections import Counter, defaultdict
from pathlib import Path

from homm4.census import eh, libraries
from homm4.core import coff, image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.project import ROOT

TABLE = tables.RETAIL / "library-objects.tsv"
ZONES = tables.RETAIL / "library-zones.tsv"
HEADER = ["start", "end", "library", "member", "compiler", "segment", "functions", "bytes", "by_bytes"]
BANNER = (f"Written by `homm4 library-objects --write` from {Path(image.pin()['path']).name} and the libraries of its row in "
          "config/project.toml. Do not edit.\n\n"
          "A stretch of .text that one object of a library fills with its sections of one name. `by_bytes` of its functions were\n"
          "found by their bytes alone, the others by their place. The library `-` is a stretch that no section of these libraries\n"
          "fits; library-zones.tsv says what stands there.")
REL32 = 0x14
#: In the counts: sections of a library that stand alone inside code of no library.
ALONE = "(alone)"


def stretches(found: list[libraries.Placed], functions: list[tables.Function], end: int) -> list[list]:
    """Rows of the table, by address. The functions between the placed sections are the unknown ones."""
    rows, at = [], found[0].at
    inside = iter(sorted(function.rva for function in functions if function.rva >= at))
    start = next(inside, end)
    for place in found:
        section = place.section
        count = 0
        while start < place.at:                 # functions in front of this section that no section covers
            count, start = count + 1, next(inside, end)
        if count:
            rows.append([at, place.at, "-", "-", "-", "-", count, place.at - at, 0])
        while start < place.at + section.section.size:
            start = next(inside, end)
        key = [section.library, section.member, section.compiler, section.section.name]
        if rows and rows[-1][2:6] == key and not count:
            row = rows[-1]
        else:
            row = [place.at, 0, *key, 0, 0, 0]
            rows.append(row)
        row[1] = at = place.at + section.section.size
        row[6] += len(section.parts)
        row[7] += section.section.size
        row[8] += len(section.parts) * (place.how == libraries.BYTES)
    count = 1 if start < end else 0
    count += sum(1 for _ in inside)
    if count:
        rows.append([at, end, "-", "-", "-", "-", count, end - at, 0])
    return rows


def zones(end: int) -> list[tuple[str, int, int]]:
    """(lib, start, end) of the stretches that library-zones.tsv names."""
    rows = [(row["lib"], int(row["start"], 16)) for row in tables.rows(ZONES)]
    return [(lib, start, stop) for (lib, start), (_, stop) in zip(rows, [*rows[1:], ("-", end)]) if lib != "-"]


def targets(program: Pe, found: list[libraries.Placed]) -> dict[str, Counter]:
    """Name of a relocation -> the addresses that the program has there, with the sections that say so."""
    where = defaultdict(Counter)
    for place in found:
        section = place.section.section
        for fixup in section.relocations:
            if fixup.symbol.storage != coff.EXTERNAL or fixup.kind not in (coff.DIR32, REL32):
                continue
            there, = struct.unpack("<i", program.read(place.at + fixup.offset, 4))
            here, = struct.unpack_from("<i", section.data, fixup.offset)
            target = there - program.base - here if fixup.kind == coff.DIR32 else place.at + fixup.offset + 4 + there - here
            where[fixup.symbol.name][target & 0xFFFFFFFF] += 1
    return where


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 library-objects", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true", help=f"replace {TABLE.relative_to(ROOT)}")
    parser.add_argument("--copies", action="store_true", help="print the sections whose relocations go elsewhere than the others'")
    args = parser.parse_args(argv)
    program = Pe(ROOT / image.pin()["path"])
    end = eh.Band(program).start
    found = libraries.placed(program, program.text.rva, end)
    rows = stretches(found, tables.functions(), end)
    objects, functions, size, sure = defaultdict(set), Counter(), Counter(), Counter()
    for before, row, after in zip([None, *rows], rows, [*rows[1:], None]):
        # A section of a library between two stretches without one is that other library's code with the same bytes.
        alone = row[2] != "-" and before and after and before[2] == after[2] == "-"
        key = (ALONE, "-") if alone else (row[2], row[4])
        objects[key].add(row[3])
        functions[key] += row[6]
        size[key] += row[7]
        sure[key] += row[8]
    rich = Counter({f"{product}/{build}": count for product, build, count in program.rich()})
    print(f"[library-objects] {image.KEY}: libraries from {found[0].at:#x} to the exception band at {end:#x}, {end - found[0].at:,} bytes")
    for library, compiler in sorted(objects):
        note = f"; the Rich header counts {rich[compiler]} objects of {compiler}" if compiler in rich else ""
        members = f"{len(objects[library, compiler]):>4} objects, " if library not in ("-", ALONE) else " " * 14
        alone = f" ({sure[library, compiler]:,} by their bytes alone)" if library not in ("-", ALONE) else ""
        print(f"[library-objects]   {library:<12} {compiler:<8} {members}{functions[library, compiler]:>5,} functions{alone}, "
              f"{size[library, compiler]:>7,} bytes{note}")
    for zone, start, stop in zones(end):
        inside = [function for function in tables.functions() if start <= function.rva < stop]
        ours = Counter()
        for place in found:
            if start <= place.at < stop:
                ours[place.section.library] += place.section.section.size
        fits = ", ".join(f"{library} {count:,}" for library, count in ours.most_common()) or "none"
        print(f"[library-objects]   {start:#x} {zone:<9} {len(inside):>5,} functions, {sum(f.size for f in inside):>7,} bytes of "
              f"{stop - start:>7,}; sections that fit: {fits}")
    where = targets(program, found)
    apart = {name: places for name, places in where.items() if len(places) > 1}
    print(f"[library-objects] {len(where) - len(apart):,} names of relocations stand at one address each, {len(apart)} at several")
    if args.copies:
        for name, places in sorted(apart.items()):
            print(f"[library-objects]   {name}: " + ", ".join(f"{rva:#x} ({count})" for rva, count in places.most_common()))
    if args.write:
        tsv.write(TABLE, HEADER, ([f"{row[0]:#x}", f"{row[1]:#x}", *row[2:]] for row in rows), BANNER)
        print(f"[library-objects] wrote {TABLE.relative_to(ROOT)}: {len(rows)} rows")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
