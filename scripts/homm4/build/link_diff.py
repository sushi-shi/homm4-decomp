"""homm4 link-diff - the image of `homm4 link` against the original.

    homm4 link-diff            the two images as a whole, then one line for each unit of another length
    homm4 link-diff UNIT...    the functions that make its length
    homm4 link-diff --write    config/link_state.tsv: how much of each section is the original, for README.md, at the same offsets and
                               with each function and variable laid beside the one of its name (homm4.build.beside)
    homm4 link-diff --beside   the functions and variables that differ when each lies beside the one of its name
    homm4 link-diff --causes   why each byte is not equal when each thing lies beside the one of its name, and all that is a mistake of
                               ours (homm4.build.causes)
    homm4 link-diff --laid     what is really wrong: the whole file, with each thing at the place that it has in the original
                               (homm4.build.laid)
    homm4 link-diff --merged   the functions that LINK made one in one of the two images and not in the other, and what went into
                               the checksum of each (homm4.build.merged)
    homm4 link-diff --shifts N the first N places in .text where the distance to the original changes, why, and what each cause does
                               to the whole section (homm4.build.steps); 0 for the sums alone, `--cause order` for one cause
    ... --image FOLDER         an image that was kept: heroes4.exe, .map, .rsp and .res, the libraries, the objects in `base` (those that
                               we make for the libraries beside the image) and symbol_names.tsv, the names of its time

LINK copies the units one behind the other, so a unit that is too long or too short moves everything behind it, and a comparison
byte by byte says little. The length of a unit is the sum of its functions, each up to the start of the next:

    there   | f 0x40 | g 0x20 | h 0x10 |                 f  +0x10   length
    here    | f 0x50 | h 0x10 | k 0x30 |                 g  -0x20   object: ours stands in another unit
                                                         k  +0x30   ours only

A shift lies between two functions that stand in order in both images. What stands between them has no partner in order: above, h is
0x10 nearer to f than in the original, `+0x10 length f` and `-0x20 object g`. A function that only stands at another place makes two
shifts, one where it is missing and one where it is, and together they are nothing.

    cause       meaning
    length      the function has another length: it is not exact
    fold        LINK kept another of several equal functions, one in another unit. It sorts all functions of the image by length and
                number of relocations, and the sort is not stable: one wrong length anywhere can change the choice everywhere
    object      an inline function that another object has first, there or here (`homm4 order`: too early, no user there)
    missing     we have no function of its names
    ours only   no function of the executable has its name: nobody calls it there, or it has another name

What counts is how many functions stand in order, the wrong lengths and the missing bytes. How many stand at their address is chance
as long as any length is wrong: a function is there only where everything in front of it adds up to zero. From the third image to
the fourth that number fell from 431 to 208, while 49 more functions stood in order and the missing bytes fell from 7,328 to 944. So
do not work on it before all lengths are right. The bytes of `fold` are chance too, until every function is right that LINK saw
(docs/matching/README.md, "What the choice among equal functions says").

The line `objects by compiler` compares the Rich headers, where LINK counts every object that it met, also one whose functions it
dropped (docs/reference/linked-objects.md). The known gaps are config/retail/gaps.tsv.

It reads the image and the map of the last `homm4 link` and compiles nothing; it says which objects are newer than the image.
`homm4 order` compares the order inside a unit, `homm4 data` the data.
"""
from __future__ import annotations

import argparse
import re
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build import merged
from homm4.build.beside import EQUAL, UNKNOWN, Beside
from homm4.build.causes import Causes
from homm4.build.laid import Laid
from homm4.build.link import FOLDER
from homm4.build.steps import CAUSES as STEP_CAUSES
from homm4.build.steps import Walk
from homm4.census.link_order import in_order
from homm4.compile import cc
from homm4.core import image, linker_map, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import sources
from homm4.match import link_state

IMAGE = image.filename()
CAUSES = ("length", "fold", "object", "missing", "ours only")
#: What the compiler numbers in our objects: a static initializer, and there also what destroys a static variable of a function,
#: which names.tsv calls after its variable.
NUMBERED = re.compile(r"_\$E\d+$")
#: A function of the staged Toolkit that has no other name (stingray.py).
STAGED = re.compile(r"stingray_([0-9a-f]+)")
NUMBERED_THERE = re.compile(r"_\$E\d+$|@\$A")


class Finding(NamedTuple):
    cause: str
    there: int                  # bytes up to the next function
    here: int
    rva: int                    # in the executable, or in ours for `ours only`
    name: str
    text: str


def spans(starts: list[int], end: int) -> dict[int, int]:
    """The distance of each function to the next one."""
    return {start: after - start for start, after in zip(starts, [*starts[1:], end])}


class Images:
    def __init__(self, folder: Path = FOLDER):
        """`folder` is that of the link, or one where an image was kept with its objects and names."""
        self.folder, kept = folder, folder.resolve() != FOLDER.resolve()
        self.objects = folder / "base" if kept else cc.BASE
        self.named = folder / model.OUTPUT.name if kept else model.OUTPUT
        self.theirs, self.ours = Pe(VIEW), Pe(folder / IMAGE)
        self.units = [unit for unit in tables.link_order() if unit.unit in sources()]
        self.names: dict[int, list[tuple[str, str]]] = defaultdict(list)
        for row in tsv.read(self.named):
            if row["kind"] in ("function", "fold"):
                self.names[int(row["rva"], 16)].append((row["scope"], model.plain(row["name"])))
        self.symbols = linker_map.symbols((folder / IMAGE).with_suffix(".map").read_text("latin-1"))
        symbols = [symbol for symbol in self.symbols if symbol.function and self.ours.in_text(symbol.rva)]
        for symbol in symbols:                  # what the link took from the original has its place there in the name
            if match := STAGED.fullmatch(symbol.name):
                self.names[int(match[1], 16)].append(("-", symbol.name))
        self.titles = {symbol.rva: symbol.name for symbol in reversed(symbols)}
        self.folded = {rva for rva, count in Counter(symbol.rva for symbol in symbols).items() if count > 1}
        everywhere = {model.plain(symbol.name): symbol.rva for symbol in symbols}
        self.statics = {(symbol.object, model.plain(symbol.name)): symbol.rva for symbol in symbols}
        self.place: dict[int, int] = {}         # RVA in the executable -> in ours
        self.back: dict[int, set[int]] = defaultdict(set)   # RVA in ours -> each one in the executable that shares a name
        for function in tables.functions():
            found = [rva for scope, name in self.names[function.rva] if not NUMBERED.match(name)
                     and (rva := everywhere.get(name) if scope == "-" else self.statics.get((scope, name))) is not None]
            if found:
                self.place[function.rva] = found[0]
                for rva in found:
                    self.back[rva].add(function.rva)
        self.home = {symbol.rva: symbol.object for symbol in symbols}
        known = {unit.unit for unit in self.units}
        self.here, self.there = defaultdict(list), defaultdict(list)
        for rva in sorted(self.titles):
            if self.home[rva] in known:
                self.here[self.home[rva]].append(rva)
        for function in tables.functions():
            if (unit := tables.unit_of(function.rva)) in known:
                self.there[unit].append(function.rva)
        self.pair_numbered()

    def newer(self) -> list[str]:
        """The units compiled since the link."""
        linked = (self.folder / IMAGE).stat().st_mtime
        return sorted(path.stem for path in self.objects.glob("[!.]*.obj") if path.stat().st_mtime > linked)

    def pair_numbered(self) -> None:
        """Pair the initializers, which the compiler numbers, and functions without a name. The names of ours say of most
        initializers where they belong, by the variable that each of them leads to. Of the rest only the unit and the place there are
        known. Where the two sides have not equally many, their lengths decide."""
        for function in tables.functions():
            found = [self.statics[key] for key in self.names[function.rva] if NUMBERED.match(key[1]) and key in self.statics]
            if found:
                self.place.setdefault(function.rva, found[0])
        there, here = self.both_lengths()
        taken = set(self.place.values())
        for unit in self.here:
            theirs = [rva for rva in self.there[unit] if rva not in self.place
                      and all(NUMBERED_THERE.search(name) for _, name in self.names[rva])]
            ours = [rva for rva in self.here[unit] if rva not in taken and NUMBERED.match(self.titles[rva])]
            if len(theirs) == len(ours):
                self.place |= zip(theirs, ours)
                continue
            lengths = [there[rva] for rva in theirs], [here[rva] for rva in ours]
            for a, b, count in SequenceMatcher(None, *lengths, autojunk=False).get_matching_blocks():
                self.place |= zip(theirs[a:a + count], ours[b:b + count])

    def both_lengths(self) -> tuple[dict[int, int], dict[int, int]]:
        return (self.lengths(self.there, [function.rva for function in tables.functions()]),
                self.lengths(self.here, list(self.titles)))

    def lengths(self, functions: dict[str, list[int]], all_: list[int]) -> dict[int, int]:
        """The span of every function of the units. What follows the last unit ends it."""
        # Libraries need not be taken in source order. The editor also has
        # library code between its reconstructed objects.
        if not image.IS_GAME:
            return spans(sorted(set(all_)), (self.ours if functions is self.here else self.theirs).text.end)
        last = functions[self.units[-1].unit][-1]
        starts = [rva for unit in self.units for rva in functions[unit.unit]]
        return spans(starts, next(rva for rva in sorted(all_) if rva > last))

    def findings(self) -> dict[str, list[Finding]]:
        there, here = self.both_lengths()
        back = defaultdict(list)
        for rva, ours in self.place.items():
            back[ours].append(rva)
        found = {}
        for unit in (unit.unit for unit in self.units):
            rows, own = [], set(self.here[unit])
            for rva in self.there[unit]:
                name, ours = next((name for _, name in self.names[rva]), "?"), self.place.get(rva)
                if ours is None:
                    rows.append(Finding("missing", there[rva], 0, rva, name, ""))
                elif ours not in own:
                    cause = "fold" if len(self.names[rva]) > 1 or ours in self.folded else "object"
                    rows.append(Finding(cause, there[rva], 0, rva, name, f"ours is in {self.home[ours]}"))
                elif back[ours][0] != rva:
                    rows.append(Finding("fold", there[rva], 0, rva, name, "ours is one function with "
                                        + self.names[back[ours][0]][0][1]))
                elif there[rva] != here[ours]:
                    rows.append(Finding("length", there[rva], here[ours], rva, name, ""))
            for ours in self.here[unit]:
                homes = [rva for rva in back[ours] if tables.unit_of(rva) == unit]
                if not back[ours]:
                    rows.append(Finding("ours only", 0, here[ours], ours, self.titles[ours], ""))
                elif not homes or back[ours][0] not in homes:
                    rva = back[ours][0]
                    cause = "fold" if len(self.names[rva]) > 1 or ours in self.folded else "object"
                    rows.append(Finding(cause, 0, here[ours], rva, self.titles[ours], f"there in {tables.unit_of(rva)}"))
            found[unit] = rows
        return found


def whole(images: Images) -> None:
    """The sections, the functions, the imports and the Rich header."""
    theirs, ours = images.theirs, images.ours
    original = link_state.original(theirs, ours)
    print(f"{'section':<10}{'there':>22}{'here':>22}{'equal bytes at the same offset':>34}")
    for section in theirs.sections:
        other = ours.section(section.name)
        size = min(section.stored, other.stored)
        same = sum(map(int.__eq__, original[section.raw:section.raw + size], ours.data[other.raw:other.raw + size]))
        print(f"{section.name:<10}{section.rva:>#12x}{section.size:>#10x}{other.rva:>#12x}{other.size:>#10x}"
              f"{same:>18,} of {section.stored:>10,}")
    own = {rva for functions in images.there.values() for rva in functions}
    paired = sorted(own & images.place.keys())
    alone = [rva for rva in paired if len(images.names[rva]) == 1 and images.place[rva] not in images.folded]
    print(f"[link-diff] {len(own):,} functions of the {image.KEY}, {len(paired):,} have a name of ours; "
          f"{sum(images.place[rva] == rva for rva in paired)} stand at their address. Of {len(alone):,} that are not merged with "
          f"others {len(in_order([images.place[rva] for rva in alone])):,} are in order")
    lists = [list(image.imports().values()) for image in (theirs, ours)]
    tables_ = [{dll: [name for other, name in rows if other == dll] for dll, _ in rows} for rows in lists]
    print(f"[link-diff] imports: {len(lists[0])} there, {len(lists[1])} here; the DLLs are "
          f"{'' if list(tables_[0]) == list(tables_[1]) else 'not '}in order, the names in "
          f"{sum(names == tables_[1].get(dll) for dll, names in tables_[0].items())} of {len(tables_[0])}"
          + "".join(f"; only {side}: {' '.join(sorted({name for _, name in set(a) - set(b)}))}"
                    for side, a, b in (("there", *lists), ("here", *reversed(lists))) if set(a) - set(b)))
    loaded = [[name for _, name in image.loaded_imports()] for image in (theirs, ours)]
    common = set(loaded[0]) & set(loaded[1])
    shared = [[name for name in names if name in common] for names in loaded]
    if first := next((at for at, pair in enumerate(zip(*shared)) if pair[0] != pair[1]), None):
        print(f"[link-diff] imports in the order of loading: behind {shared[0][first - 1]} follows {shared[0][first]} there, "
              f"{shared[1][first]} here")
    rich = [{(product, build): count for product, build, count in image.rich()} for image in (theirs, ours)]
    print("[link-diff] objects by compiler: " + (", ".join(
        f"{product}/{build} {rich[0].get((product, build), 0)} there {rich[1].get((product, build), 0)} here"
        for product, build in sorted(rich[0].keys() | rich[1].keys())
        if rich[0].get((product, build)) != rich[1].get((product, build))) or "the same"))
    if image.IS_GAME:
        print("[link-diff] C files stand for GameSpy's library (docs/cleanup/levers.md)")
    for gap in tables.gaps():
        print(f"[link-diff] known gap: {gap.section} {gap.start + theirs.base:#x}, {gap.end - gap.start:,} bytes between "
              f"{gap.before} and {gap.after}: {gap.conclusion}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog=f"{image.command()} link-diff", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*", help="show its functions")
    parser.add_argument("--shifts", type=int, metavar="N", help="the first N places where .text gets out of step, 0 for the sums alone")
    parser.add_argument("--cause", action="append", choices=STEP_CAUSES, help="only steps of this cause, with --shifts")
    parser.add_argument("--beside", action="store_true", help="what differs when each thing lies beside the one of its name")
    parser.add_argument("--causes", action="store_true", help="why each byte that is not equal by name is not, and all mistakes")
    parser.add_argument("--laid", action="store_true", help="what is wrong in the file apart from the places of the things")
    parser.add_argument("--merged", action="store_true", help="functions that are one in one image and several in the other")
    parser.add_argument("--write", action="store_true", help="record the selected program in its own link_state table")
    parser.add_argument("--image", type=Path, default=FOLDER, metavar="FOLDER", help="an image that was kept, not the last one")
    options = parser.parse_args(argv)
    named = options.unit
    if strangers := [unit for unit in named if unit not in sources()]:
        raise SystemExit(f"[link-diff] config/units.toml has no unit {', '.join(strangers)}")
    kept = options.image.resolve() != FOLDER.resolve()
    for path in (options.image / IMAGE, options.image / model.OUTPUT.name if kept else model.OUTPUT):
        if not path.is_file():
            raise SystemExit(f"[link-diff] {path} does not exist: run `{image.command()} link`")
    images = Images(options.image)
    if newer := images.newer():
        print(f"[link-diff] newer than the image, so what is said of them may be wrong: {len(newer)} objects, " + " ".join(newer[:8]))
    if options.write:
        if kept and options.image.resolve() != (FOLDER / "exact").resolve():
            raise SystemExit(f"[link-diff] --write is for the last `{image.command()} link` and `{image.command()} link --exact`")
        sections = {name: (row[EQUAL], row[UNKNOWN]) for name, row in Beside(images).measure().items() if name != ".rsrc"}
        state = link_state.measure(images.theirs, images.ours, sections)
        link_state.write(state, link_state.EXACT if kept else link_state.STATE)
        for part in state.parts:
            print(f"[link-diff] {part.name:<10} {part.same:>9,} of {part.bytes:>9,} bytes are the original's"
                  + (f"; beside each other by name {part.beside:,}, unknown {part.unknown:,}" if part.beside else ""))
        return 0
    if options.beside:
        for line in Beside(images).lines():
            print(line)
        return 0
    if options.causes:
        for line in Causes(Beside(images)).lines():
            print(line)
        return 0
    if options.laid:
        for line in Laid(Beside(images)).lines():
            print(line)
        return 0
    if options.merged:
        for line in merged.lines(images):
            print(line)
        return 0
    found = images.findings()
    if named:
        for unit in named:
            print(f"[link-diff] {unit}: {sum(row.here - row.there for row in found[unit]):+#x}" if found[unit]
                  else f"[link-diff] {unit}: the right length")
            for row in sorted(found[unit], key=lambda row: (CAUSES.index(row.cause), row.rva)):
                print(f"  {row.cause:<10} {row.here - row.there:>+#8x}  {row.rva + images.theirs.base:#x} {row.name}"
                      + (f"\n  {'':<20} {row.text}" if row.text else ""))
        return 0
    whole(images)
    if options.shifts is not None:
        walk = Walk(Beside(images))
        for line in walk.list_steps(options.shifts, options.cause or STEP_CAUSES) if options.shifts else ():
            print(line)
        for line in walk.summary():
            print(line)
        return 0
    print(f"\n{'unit':<34}{'address':>10}{'moved':>10}{'length':>10}  " + "".join(f"{cause:>12}" for cause in CAUSES))
    total, moved = Counter(), 0
    for unit in images.units:
        by_cause = Counter()
        for row in found[unit.unit]:
            by_cause[row.cause] += row.here - row.there
            total[row.cause, row.here > row.there] += row.here - row.there
        change = by_cause.total()
        if change:
            print(f"{unit.unit:<34}{unit.start + images.theirs.base:>#10x}{moved:>+#10x}{change:>+#10x}  "
                  + "".join(f"{f'{by_cause[cause]:+#x}' if by_cause[cause] else '-':>12}" for cause in CAUSES))
        total["longer" if change > 0 else "shorter" if change else "right"] += 1
        moved += change
    print(f"[link-diff] {len(images.units)} units, {total['right']} have the right length, {total['longer']} are longer, "
          f"{total['shorter']} shorter; bytes: "
          + ", ".join(f"{cause} {total[cause, True]:+,} {total[cause, False]:+,}" for cause in CAUSES))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
