"""homm4 sema dropped - the functions of our source that LINK drops, and what else has them.

    homm4 sema dropped [UNIT...]        what no other program confirms, in these units or in all
    homm4 sema dropped --write-readme   the same as docs/todos/dropped-functions.md

    our objects - the map of the last link --> what LINK dropped --+
    the debug objects beside symbols/shapes.tsv (2002) ------------+--> confirmed, other in 2002, unknown to 2002
    retail/editor-pairs.tsv, older-versions.tsv, mac-pairs.tsv ----+
    reviews/absent.tsv, inlines/lost.tsv ----------------------------> what 2002 has and we lack

Nobody calls these functions, so the executable has no code of them and no score knows of them. But LINK sorts them with all others before
it chooses among equal functions, so one too many or too few gives other choices (docs/reference/linked-objects.md).
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from typing import NamedTuple

from homm4.build import forced, link_diff
from homm4.cleanliness import scan
from homm4.compile import cc
from homm4.core import coff, tables, tsv
from homm4.core.project import ROOT, sources
from homm4.core.undname import spelled
from homm4.model import plain
from homm4.sema import open_forms, shape
from homm4.sema.function import die

PAGE, RETAIL = ROOT / "docs/todos/dropped-functions.md", ROOT / "config/retail"
EQUAL, OTHER_PROGRAM, DIFFERS, UNKNOWN = "equal", "another program", "differs", "unknown"
NO_CALL = "no call"
MEANING = {EQUAL: "2002 has them, with the same size and calls",
           OTHER_PROGRAM: "2002 does not confirm them, but another program has the code of our text",
           DIFFERS: "[2002 has them in another form](#other-in-2002)", UNKNOWN: "[2002 does not have them](#not-in-2002)"}


class Dropped(NamedTuple):
    unit: str
    name: str                   # decorated
    size: int                   # of the section
    relocations: int
    witness: str
    why: str                    # what is known of the difference, or which program has it


def newest() -> link_diff.Images:
    """The last image, stock or forced: LINK drops the same functions in both."""
    folders = [folder for folder in (forced.FOLDER.parent, forced.FOLDER) if (folder / "heroes4.map").is_file()]
    if not folders:
        die("run `homm4 link` first")
    return link_diff.Images(max(folders, key=lambda folder: (folder / "heroes4.map").stat().st_mtime))


def of_2002(unit: str) -> tuple[dict[str, bool], Counter[str]]:
    """The functions of a debug object that 2002 has, by plain name, and whether they are equal there. And how often the object calls each
    function: this build expands nothing, so its calls are those of the source."""
    called = Counter(plain(fixup.symbol.name) for section in shape.object_of(unit).sections if section.code for fixup in section.relocations)
    return {plain(row.name): row.verdict in (shape.EQUAL, shape.UNUSED) for row in shape.rows(unit) if row.ours and row.debug}, called


def functions() -> tuple[Counter[str], list[tuple[str, str, int, int]]]:
    """How many functions of ours stand in the program and how many were dropped, and the dropped ones: unit, name, size, relocations."""
    images = newest()
    there = {(symbol.object if symbol.static else "-", plain(symbol.name)) for symbol in images.symbols if symbol.function}
    first, texts = {}, set()                # the first copy of an inline function is the one that LINK takes
    for unit in tables.link_order():
        if unit.unit in sources() and unit.lib != "zlib":
            object_ = coff.Coff.read(cc.BASE / f"{unit.unit}.obj")
            for entry in forced.entries(unit.unit, object_):
                key = unit.unit if entry.static else "-", entry.name
                symbol = next(one.name for one in object_.symbols if one.section == entry.section and one.name != ".text")
                first.setdefault(key, (unit.unit, symbol, len(entry.own[-1]), len(entry.refers), entry))
                if key in there and entry.static:
                    texts.add(entry.own)
    # The map does not have a static function that was merged with another one.
    lost = [row[:4] for key, row in first.items() if key not in there and not (row[4].static and row[4].own in texts)]
    return Counter(program=len(first) - len(lost), dropped=len(lost)), lost


def programs() -> dict[str, str]:
    """Plain name -> the program that has the code of our text, byte for byte or but for addresses."""
    found = {plain(row["function"]): " and ".join(version for version in ("1.0", "1.1", "2.2") if row[version] == "same")
             for row in tsv.read(RETAIL / "older-versions.tsv") if not row["function"].startswith("0x")}
    return {name: f"in {versions}" for name, versions in found.items() if versions} | {
        plain(row["name"]): "in the campaign editor" for row in tsv.read(RETAIL / "editor-pairs.tsv")}


def collect() -> tuple[Counter[str], list[Dropped]]:
    units = [unit for unit in scan.units() if unit in sources()]
    count, lost = functions()
    with ProcessPoolExecutor(scan.JOBS) as pool:
        debug: dict[str, bool] = {}
        calls: Counter[str] = Counter()
        for own, called in pool.map(of_2002, units, chunksize=4):
            calls += called
            for name, equal in own.items():
                debug[name] = debug.get(name, False) or equal
    notes = {plain(one.form.name): f"{one.state}: {one.newest.removeprefix(f'{one.state}: ')}".rstrip(": -")
             for one in open_forms.collect(units) if one.state != open_forms.EQUAL}
    mac = {plain(row["name"]) for row in tsv.read(RETAIL / "mac-pairs.tsv")}
    other, found = programs(), []
    for unit, symbol, size, relocations in lost:
        name = plain(symbol)
        witness = (EQUAL if debug.get(name) else OTHER_PROGRAM if name in other else DIFFERS if name in debug else UNKNOWN)
        why = {OTHER_PROGRAM: other, DIFFERS: notes}.get(witness, {}).get(name, "")
        if witness == UNKNOWN:
            why = f"{calls[name]} call{'s' * (calls[name] > 1)}" if calls[name] else NO_CALL
        if witness in (DIFFERS, UNKNOWN) and name in mac:
            why = f"the Mac program has a pair{'; ' if why else ''}{why}"
        found.append(Dropped(unit, symbol, size, relocations, witness, why))
    return count, found


def placeholders() -> dict[str, int]:
    """SmartHeap has none: what of its dropped functions is known stands in vendor/smartheap-6.01 as source."""
    return {"GameSpy": len(tsv.read(RETAIL / "gamespy.tsv"))}


def lines(found: list[Dropped], witness: str) -> list[str]:
    text, units = spelled([one.name for one in found]), defaultdict(list)
    for one in found:
        if one.witness == witness:
            units[one.unit].append(one)
    return [line for unit, own in sorted(units.items(), key=lambda item: (-len(item[1]), item[0]))
            for line in (f"**{unit}**, {len(own)}", "",
                         *(f"- `{text[one.name]}` {one.size}/{one.relocations}" + (f": {open_forms.cell(one.why)}" if one.why else "")
                           for one in sorted(own, key=known)), "")]


def known(one: "Dropped") -> bool:
    """Whether its note says why 2002 has another form."""
    return one.why.startswith((f"{open_forms.CHANGED}: ", f"{open_forms.EXPLAINED}: "))


def write() -> int:
    count, found = collect()
    by, held = Counter(one.witness for one in found), placeholders()
    settled = sum(one.witness == DIFFERS and known(one) for one in found)
    lacking = [row for row in tsv.read(tables.ABSENT) if row["verdict"] in ("not determinable", "open")]
    page = [
        "<!-- Written by `homm4 sema dropped --write-readme`; do not edit. -->", "# Functions that LINK drops", "",
        "Nobody calls these functions of our source, so the executable has no code of them, and no score knows whether they are right. The",
        "executable shows them all the same, together: LINK sorts all functions by length and number of relocations, those that it drops",
        "too, before it [chooses among equal ones](../matching/README.md#what-the-choice-among-equal-functions-says). One function too many or",
        "too few changes more than half of the choices, at all lengths. So the stock link gives the original's choices only when this list is",
        "right to the last function. Until then nothing gets visibly better on the way.", "",
        "| Functions of our source | |", "| --- | ---: |", f"| in the program, or merged with an equal one there | {count['program']:,} |",
        f"| dropped | {count['dropped']:,} |", *(f"| - {text} | {by[witness]:,} |" for witness, text in MEANING.items()),
        f"| [2002 has them, and we do not](#in-2002-and-not-with-us), with a body that is not known | {len(lacking)} |",
        *(f"| placeholders for dropped functions of {library} | {number} |" for library, number in held.items()), "",
        "\"The same size and calls\" is the size of the unoptimized build and the places of its calls, not the code. 160/4 behind a name means",
        "160 bytes and 4 relocations in our object, and LINK sorts by these two.", "",
        "## Other in 2002", "",
        f"Each is a form that the developers did not write, or a change of Complete. For {settled} of the {by[DIFFERS]} the reason is known",
        "(\"changed\" or \"explained\"): they were compiled without it and were equal, or the difference is accounted for. The others stand first in their unit.",
        "", *lines(found, DIFFERS),
        "## Not in 2002", "",
        f"New in Complete, or renamed. {sum(one.witness == UNKNOWN and NO_CALL not in one.why for one in found)} are called in our source, as "
        "often as the list says, and the compiler expands them everywhere, so the",
        "executable has their statements in the callers. That proves the statements, not that they were a function of their own. For 15 this was",
        "tried on 26 December 2026: written out in the callers, 13 make the callers differ from the executable, `raise_skill` and `initialize` do",
        "not. The names are ours where nothing else is said.", "",
        "Of those without a call the comment in the source says what shows them: the campaign editor has the code of our text or calls them",
        "(`campaign_position_choice`, `map_renderer`, `mini_map_renderer`), 2002 has the function in another class (`is_river`,",
        "`calculate_purchase_options`), or only its use of a file stream is known (`load_carryover_file`).", "", *lines(found, UNKNOWN),
        "## In 2002, and not with us", "",
        "Complete has the units of these functions, so its source probably still had them. The notes on their bodies are in [lost",
        "bodies](../reference/lost-bodies.md) and `config/reviews/absent.tsv`.", "",
        *(f"- `{text}` in {row['unit']}" for row, text in zip(lacking, spelled([row["name"] for row in lacking]).values())), ""]
    changed = tsv.write_if_changed(PAGE, ("\n".join(page).rstrip() + "\n").encode())
    print(f"[dropped] {PAGE.relative_to(ROOT)} {'written' if changed else 'is up to date'}: {count['dropped']} dropped, "
          + ", ".join(f"{number} {witness}" for witness, number in by.items()))
    return 0


def run(args: argparse.Namespace) -> int:
    if strangers := [unit for unit in args.unit if unit not in scan.units()]:
        die(f"config/units.toml has no unit {', '.join(strangers)}")
    if args.write_readme:
        return write()
    _, found = collect()
    for witness in (DIFFERS, UNKNOWN):
        own = lines([one for one in found if not args.unit or one.unit in args.unit], witness)
        print("\n".join([f"[dropped] {MEANING[witness].partition(']')[0].lstrip('[')}", *own]))
    return 0


def options(parser: argparse.ArgumentParser) -> None:
    parser.set_defaults(run=run)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--write-readme", action="store_true", help="write docs/todos/dropped-functions.md")
