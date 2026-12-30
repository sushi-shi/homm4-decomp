"""homm4 names-in-front - how many names more the compiler has to count in front of a unit, so that each function is the original's.

    homm4 names-in-front                    whether the table is right: a row that nothing needs, a number that does not fit any more, a
                                            unit that has a function below 100 and no row
    homm4 names-in-front --write            the table made again, for the units with a function below 100 and those that have a row
    homm4 names-in-front --write UNIT...    only the rows of these units
    homm4 names-in-front UNIT...            which numbers give each function of these units its code
    homm4 --image editor names-in-front     the same for the campaign editor, which has a table of its own

    the unit's source, with 0 to 63 names more --CL--> build/told/trial/ --> the functions that are the original's with each number
                                                                             |
    config/exact/names-in-front.tsv <-- the middle of the longest run of numbers with which all of them are

The number of the names in front decides which of two equal loads or registers comes first in a few functions, and every 64 names the same
again (docs/vc6/counters.md). Most names of the headers are ours, so no source can tell the original's number. It is told to the
compiler, as the exact link tells LINK what only chance decided: homm4.core.names_in_front. docs/reference/names-in-front.md says more.
"""
from __future__ import annotations

import argparse
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from itertools import product

from homm4.build import build
from homm4.compare import normalize
from homm4.compile import cc
from homm4.core import coff, image, names_in_front, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources
from homm4.match import status

TRIAL = cc.TOLD / "trial" / image.KEY
NUMBERS = range(names_in_front.PERIOD)
JOBS = 6                                # compiles at a time: the machine is shared
COLUMNS = ["unit", "names", "fits", "turns"]
BANNER = f"""GENERATED: `{image.command()} names-in-front --write` makes it again. What the compiler is told: it counts `names` names more in
front of the unit. docs/reference/names-in-front.md.
fits: all numbers with which every function of the unit is the original's; 64 more are the same again.
turns: the functions that are not the original's without it."""

Wrong = dict[int, frozenset[str]]       # so many names more -> the functions that are then another one than the original's


def wrong(task: tuple[str, int]) -> frozenset[str]:
    unit, more = task
    out = TRIAL / unit / str(more) / f"{unit}.obj"
    out.parent.mkdir(parents=True, exist_ok=True)
    cc.compile_to(out, unit, cc.flags_of(unit), more=more)
    comparison = normalize.of(unit, Pe(VIEW), coff.Coff.read(out))
    out.unlink()
    return frozenset(comparison.title(rva) for rva, same in comparison.exact().items() if not same)


def tried(units: list[str], numbers: range | tuple[int, ...] = NUMBERS) -> dict[str, Wrong]:
    """Each unit compiled with each of the numbers."""
    if strangers := set(units) - set(sources()):
        raise SystemExit(f"[names-in-front] {image.KEY} has no unit {', '.join(sorted(strangers))}")
    for header in {cc.header_of(cc.flags_of(unit), "/Yu") for unit in units} - {None}:
        cc.compile_unit(cc.maker(header), debug=False)
    tasks, found = list(product(units, numbers)), defaultdict(dict)
    with ProcessPoolExecutor(JOBS) as pool:
        for (unit, more), functions in zip(tasks, pool.map(wrong, tasks)):
            found[unit][more] = functions
    return found


def runs(numbers: list[int]) -> list[tuple[int, int]]:
    """The first and the last one of each run. One that goes on from 63 to 0 is two here."""
    found = []
    for number in numbers:
        if found and found[-1][1] == number - 1:
            found[-1] = found[-1][0], number
        else:
            found.append((number, number))
    return found


def spelled(numbers: list[int]) -> str:
    return ", ".join(f"{first} to {last}" if last > first else str(first) for first, last in runs(numbers)) or "none"


def open_functions() -> dict[str, list[str]]:
    """Unit -> its functions below 100 by the last build, or by the banked scores where there was none here."""
    found = defaultdict(list)
    for row in status.projected().values():
        if row.cur is not None and not status.exact(row.cur):
            found[row.unit].append(row.name)
    return found


def row_of(unit: str, found: Wrong) -> tuple[str, int, str, str] | None:
    """The row of a unit, or nothing where the number makes no difference or none fits. It also says what no number helps."""
    never = frozenset.intersection(*found.values())
    if never:
        print(f"[names-in-front] {unit}: with no number the original's, so something else is wrong: {' '.join(sorted(never))}")
    turned, fits = found[0] - never, [more for more, functions in found.items() if functions == never]
    if not turned:
        return None
    if not fits:
        fewest = min(NUMBERS, key=lambda more: len(found[more]))
        print(f"[names-in-front] {unit}: no number fits all of its functions. With {fewest} these are not the original's: "
              f"{' '.join(sorted(found[fewest] - never))}. `{image.command()} names-in-front {unit}` shows what each one allows")
        return None
    first, last = max(runs(fits), key=lambda run: run[1] - run[0])     # the middle of it still fits when a header gets some names more
    return unit, (first + last) // 2, spelled(fits), " ".join(sorted(turned))


def write(units: list[str]) -> int:
    before = {row["unit"]: row for row in tsv.read(cc.IN_FRONT)} if cc.IN_FRONT.is_file() else {}
    gone = sorted(before.keys() - sources().keys())
    asked = units or sorted((open_functions().keys() | before.keys()) & sources().keys())
    if makers := [unit for unit in asked if cc.header_of(cc.flags_of(unit), "/Yc")]:
        raise SystemExit(f"[names-in-front] {' '.join(makers)} writes the precompiled header, and every unit counts on from its names")
    kept = [tuple(row[column] for column in COLUMNS) for unit, row in before.items() if units and unit not in units and unit not in gone]
    found = tried(asked)
    made = [row for unit in asked if (row := row_of(unit, found[unit]))]
    if made or before:
        tsv.write(cc.IN_FRONT, COLUMNS, sorted([*kept, *map(lambda row: tuple(map(str, row)), made)]), BANNER)
    now = {unit: int(names) for unit, names, *_ in made}
    for unit, names, fits, turns in made:
        print(f"[names-in-front] {unit}: {names} names more, of {fits}: {turns}")
    if away := [*gone, *(unit for unit in asked if unit in before and unit not in now)]:
        print(f"[names-in-front] without a row now: {' '.join(away)}")
    print(f"[names-in-front] {cc.IN_FRONT.relative_to(ROOT)}: {len(made) + len(kept)} units")
    cc.names_more.cache_clear()
    if changed := [unit for unit in asked if now.get(unit, 0) != int(before[unit]["names"] if unit in before else 0)]:
        build.make(changed)
        status.movements(changed)
    return int(any(found[unit][now.get(unit, 0)] for unit in asked))


def check() -> int:
    rows, lines, open_ = tsv.read(cc.IN_FRONT) if cc.IN_FRONT.is_file() else [], [], open_functions()
    units = [row["unit"] for row in rows if row["unit"] in sources()]
    for row in rows:
        unit, more = row["unit"], int(row["names"])
        if unit not in units:
            lines.append(f"{unit}: stale, there is no such unit")
            continue
        found = tried([unit], (0, more))[unit]
        if not found[0] - found[more]:
            lines.append(f"{unit}: not needed, the functions are the same without it")
        elif left := found[more]:
            lines.append(f"{unit}: {more} does not fit any more: {' '.join(sorted(left))}")
    lines += [f"{unit}: below 100 and without a row: {' '.join(sorted(names))}" for unit, names in sorted(open_.items()) if unit not in units]
    for line in lines:
        print(f"[names-in-front] {line}")
    print(f"[names-in-front] {len(rows)} units are told a number" + (f"; `{image.command()} names-in-front --write` makes the table again"
                                                                     if lines else ", all of them right and needed" if rows else ""))
    return int(bool(lines))


def show(units: list[str]) -> int:
    for unit, found in tried(units).items():
        print(f"{unit}: all functions with {spelled([more for more in NUMBERS if not found[more]])}")
        for name in sorted(frozenset.union(*found.values())):
            print(f"    {spelled([more for more in NUMBERS if name not in found[more]])}: {name}")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog=f"{image.command()} names-in-front", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--write", action="store_true", help=f"write {cc.IN_FRONT.relative_to(ROOT)}, and build the units whose number changed")
    args = parser.parse_args(argv)
    return write(args.unit) if args.write else show(args.unit) if args.unit else check()


if __name__ == "__main__":
    raise SystemExit(main())
