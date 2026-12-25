"""homm4 second-target - our source with the compiler of the Traditional Chinese edition, against that program.

    homm4 second-target UNIT...                  compile these units with it; how many functions are the same, and those that are not
    homm4 sema diff TARGET --second-target       one function, with every view of `sema diff`; `base` is ours, `target` the program
    homm4 second-target --editor [--find] UNIT...    another program: the campaign editor of Complete has functions that LINK dropped
                                                 from the game. homm4.sema.editor_target tells how; the rest here is about the first
    homm4 second-target --editor --order UNIT...     and the order of its functions, against ours: homm4.sema.editor_order

The localizer linked Complete's source with Visual C++ 6.0 as it was released; Complete was made with Service Pack 5. Both compilers
expand the same inline functions at slightly other prices and keep other traces of how a statement was written:

    source --+-- SP5 (msvc6-sp5) --> object == heroes4.exe             the target: `homm4 build`
             +-- RTM (msvc6-rtm) --> object == Chinese heroes4.exe     evidence about the same text: this command

A function that is equal in the first line and not in the second is written otherwise than the original, or the localizer changed it. The
signs of such a change: another constant, a member or a call more that neither Complete nor the debug build of 2002 has, the line number
of an assert.

Evidence only: no score and no ledger knows of it, and an equal function proves its text no more than one compiler does. Two compilers
share the prices of the inliner, so a statement that the original never had can suit both. Ask `homm4 sema shape` too, before a form that
was found here goes in.

    column    meaning
    here      how equal ours is with Complete, in percent, by the last build
    there     how equal ours is with the Chinese program
    code      `same`: both programs have the same instructions there, else how alike they are. Far below 0.5 the pair may be wrong
    what      `code`: other instructions; `number`: only a constant or an offset, first ours and then theirs, which is most often the
              localizer's change; `leads elsewhere`: a call or an address leads to another thing. `ours stands at` an address: there
              the Chinese program has exactly our code, so the pair is wrong and the function is probably the same

A field is only compared where equal functions of both programs say what its place there is in Complete. The exception tables are not
compared. A unit takes some seconds; the first run in a checkout pairs the functions of both programs (census.second_program).
Needs `homm4 init --cht-exe FILE` and `nix build .#second-toolchain -o build/second-target/toolchain`.
"""
from __future__ import annotations

import argparse
import difflib
from collections import defaultdict
from functools import cache, cached_property
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build import build
from homm4.census import second_program
from homm4.compare import normalize, report
from homm4.compile import cc
from homm4.core import coff, hold, tsv, wine
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import SPEC, find_ci, sources
from homm4.match import status
from homm4.sema import editor_order, editor_target, listing
from homm4.sema.function import Function, SourceMap, disassemble, single, source_map

TREE = second_program.FOLDER / "toolchain"
OBJECTS = second_program.FOLDER / "objects"


class Pair(NamedTuple):
    """A function of the unit, as normalize.Writer takes it: its bytes, and offset, kind, name and addend of each field."""
    rva: int
    ours: tuple[bytes, list[tuple[int, int, str, int]]]
    theirs: tuple[bytes, list[tuple[int, int, str, int]]]

    @property
    def difference(self) -> str | None:
        (mine, fields), (code, places) = self.ours, self.theirs
        if [field[:2] for field in fields] != [field[:2] for field in places] or blank(mine, fields) != blank(code, places):
            return "code"
        return next((f"+{offset:#x} leads elsewhere: {name}{f' + {addend:#x}' if addend else ''}, ours {own}"
                     for (_, _, own, extra), (offset, _, name, addend) in zip(fields, places)
                     if (model.plain(own), extra) != (model.plain(name), addend)), None)


def blank(code: bytes, fields: list[tuple[int, int, str, int]]) -> bytes:
    """The code with its fields zero."""
    code = bytearray(code)
    for offset, *_ in fields:
        code[offset:offset + 4] = bytes(4)
    return bytes(code)


def compile_unit(unit: str) -> Path:
    """Our object of the unit from the second compiler, up to date."""
    row = SPEC["second_toolchain"]
    if not (TREE / "bin").is_dir():
        raise SystemExit(f"[second-target] {row['name']} is missing: nix build .#second-toolchain -o {TREE.relative_to(cc.ROOT)}")
    flags, out = cc.flags_of(unit), OBJECTS / f"{unit}.obj"
    if header := cc.header_of(flags, "/Yu"):
        compile_unit(cc.maker(header))
    record, include = out.with_suffix(".obj.key"), cc.search(row["headers"])
    now = cc.key(unit, cc.inputs(unit), [str(TREE.resolve()), *flags, f"INCLUDE={include}"], cc.clock(unit))
    if out.is_file() and record.is_file() and record.read_text() == now:
        return out
    OBJECTS.mkdir(parents=True, exist_ok=True)
    record.unlink(missing_ok=True)
    out.unlink(missing_ok=True)
    wine.gather()
    code, text = wine.run([str(find_ci(TREE / "bin", "cl.exe")), *flags, f"/Fo{out.name}", wine.drive(sources()[unit].path)],
                          cwd=OBJECTS, outputs=[out], clock=cc.clock(unit), INCLUDE=include)
    if code:
        out.unlink(missing_ok=True)
        raise SystemExit(f"[second-target] {unit} with {row['name']}:\n{text}")
    if ("C++", row["probe"]) not in stamps(out):
        raise SystemExit(f"[second-target] {out} was not made by build {row['probe']}")
    record.write_text(now)
    return out


def stamps(path: Path) -> set[tuple[str, int]]:
    """The compiler and build that an object names."""
    kinds = {10: "C", 11: "C++"}
    return {(kinds.get(symbol.value >> 16, "?"), symbol.value & 0xFFFF)
            for symbol in coff.Coff.read(path).symbols if symbol.name == "@comp.id"}


@cache
def paired() -> dict[int, dict[str, str]]:
    second_program.refresh()
    return {int(row["rva"], 16): row for row in tsv.read(second_program.FUNCTIONS)}


@cache
def fields() -> dict[int, list[dict[str, str]]]:
    found = defaultdict(list)
    for row in tsv.read(second_program.FIELDS):
        found[int(row["there"], 16)].append(row)
    return found


class Comparison(normalize.Comparison):
    """Ours against the Chinese functions, which stand under the addresses of their pairs in Complete."""
    #: function and offset of a field -> its places in Complete, where the linker of the Chinese program folded several into one
    folded: dict[tuple[int, int], set[int]]

    def their_place(self, theirs: normalize.Theirs, rva: int, raw: tuple[str, int] | None) -> tuple[str, int]:
        """`raw` is what compare() knows already. The function there has another length than its pair, so the address alone does not
        say whether a field leads into the function itself."""
        if raw:
            return raw
        name = self.names.main(rva)
        return (name, 0) if name else self.constants.get(rva, (self.display(rva), 0))

    def aligned(self):
        return ((fixup, rva) for fixup, rva in super().aligned() if self.image.section_at(rva))

    def pair_at(self, rva: int) -> Pair:
        ours, theirs = self.pairs[rva], self.theirs[rva]
        mine = [(fixup.offset, fixup.kind, *self.our_place(rva, ours, fixup)) for fixup in ours.fixups]
        places = [(offset, kind, *self.their_place(theirs, place, raw)) for offset, kind, place, raw in theirs.fixups]
        if [field[:2] for field in mine] == [field[:2] for field in places]:
            places = [own if self.says_nothing(rva, fixup, own, theirs.fixups[at]) else places[at]
                      for at, (fixup, own) in enumerate(zip(ours.fixups, mine))]
        return Pair(rva, (ours.data, mine), (theirs.data, places))

    def says_nothing(self, rva: int, ours: normalize.Fixup, own: tuple[int, int, str, int], theirs: tuple) -> bool:
        """Whether this field cannot speak against ours: nothing tells what the place there is, it is one of several that were folded,
        or Complete has no such function because its compiler expanded it everywhere. A text without an address does speak: Complete
        has another one."""
        offset, _, place, _ = theirs
        others = self.folded.get((rva, offset), ())
        nameless = own[2] == ours.symbol.name and self.address(ours.symbol) is None and not normalize.LITERAL.match(own[2])
        return place >= self.image.end or nameless or own[2:] in {self.their_place(self.theirs[rva], other, None) for other in others}


def compare(unit: str) -> Comparison:
    """The unit with the second compiler against the second program; the unit itself must be built."""
    image, program = Pe(VIEW), Pe(second_program.PROGRAM)
    ours, names, theirs, folded = coff.Coff.read(compile_unit(unit)), model.Names(unit, image), {}, {}
    first = normalize.of(unit, image, ours)
    for rva in first.theirs.keys() & paired().keys():
        there, size, found = int(paired()[rva]["there"], 16), int(paired()[rva]["size"], 16), []
        for row in fields()[there]:
            offset, raw = int(row["offset"], 16), None
            if row["place"].startswith("there_"):
                place, raw = image.end + int(row["place"].removeprefix("there_"), 16), (row["place"], 0)
            elif row["place"].startswith("+"):
                place, raw = rva + int(row["place"], 16), (first.title(rva), int(row["place"], 16))
            else:
                place, *others = (int(text, 16) for text in row["place"].split(","))
                if others:
                    folded[rva, offset] = {place, *others}
                if first.stubs.get(rva) in (place, *others):
                    raw = (f"__ehhandler${first.title(rva)}", 0)
            found.append((offset, int(row["kind"]), place, raw))
        theirs[rva] = normalize.Theirs(rva, program.read(there, size), found)
    comparison = Comparison(ours, theirs, names, image, first.funclets, first.stubs, first.learned)
    comparison.folded = folded
    return comparison


def texts(comparison: Comparison, rva: int) -> tuple[str, str]:
    """llvm-objdump's text of both sides."""
    pair, title = comparison.pair_at(rva), comparison.title(rva)
    sides = []
    for code, places in (pair.ours, pair.theirs):
        writer = normalize.Writer()
        writer.add(title, code, places)
        sides.append(disassemble(single(writer.object, title)))
    return sides[0], sides[1]


class SecondFunction(Function):
    """One function for the views of `homm4 sema diff`."""

    @cached_property
    def comparison(self) -> Comparison:
        if not self.compiled:
            raise SystemExit(f"[second-target] {self.name} [{self.unit}] has no source")
        found = compare(self.unit)
        if self.rva not in found.theirs or self.rva not in found.pairs:
            raise SystemExit(f"[second-target] {self.name} has no pair in the Chinese program" if self.rva not in found.theirs
                             else f"[second-target] our object of {self.unit} has no {self.name}")
        return found

    @cached_property
    def base(self) -> str:
        return texts(self.comparison, self.rva)[0]

    @cached_property
    def target(self) -> str:
        return texts(self.comparison, self.rva)[1]

    @property
    def score(self) -> float | None:
        return likeness(self.base, self.target) if self.comparison.pair_at(self.rva).difference else 100.0

    @property
    def findings(self) -> list[tuple[str, str]]:
        difference = self.comparison.pair_at(self.rva).difference
        return [("second-target", difference)] if difference and difference != "code" else []

    def source_map(self) -> SourceMap | None:
        return source_map(self.comparison.ours.object, self.comparison.pairs[self.rva].symbol.name)


def explain(comparison: Comparison, rva: int, found: str) -> tuple[float, str]:
    """(how equal, what differs) of a function that is not the same."""
    if found != "code":
        return 99.99, found
    pair = comparison.pair_at(rva)
    ours, theirs = texts(comparison, rva)
    mine, code = blank(*pair.ours), blank(*pair.theirs)
    if len(mine) == len(code) and listing.norm(ours) == listing.norm(theirs):
        at = next(at for at, (one, other) in enumerate(zip(mine, code)) if one != other)
        found = f"number at +{at:#x}: {mine[at]:#x}, there {code[at]:#x}"
    elif places := standing(mine, [field[0] for field in pair.ours[1]]):
        found += f"; ours stands at {', '.join(f'{place + comparison.image.base:#x}' for place in places[:4])}"
    return likeness(ours, theirs), found


def standing(code: bytes, fields: list[int]) -> list[int]:
    """Where the Chinese program has this code, whatever its fields hold. A function short enough to stand anywhere says nothing."""
    if len(code) - 4 * len(fields) < second_program.ANCHOR:
        return []
    program = Pe(second_program.PROGRAM)
    text, starts = program.read(program.text.rva, program.text.stored), [0, *(field + 4 for field in fields)]
    pieces = [(start, code[start:end]) for start, end in zip(starts, [*fields, len(code)]) if end > start]
    first, longest = max(pieces, key=lambda piece: len(piece[1]))
    found, at = [], text.find(longest)
    while at >= 0:
        if at >= first and all(text.startswith(piece, at - first + start) for start, piece in pieces):
            found.append(program.text.rva + at - first)
        at = text.find(longest, at + 1)
    return found


def likeness(ours: str, theirs: str) -> float:
    """The share of equal instructions, below 100 because something differs."""
    return min(99.99, 100 * difflib.SequenceMatcher(None, listing.norm(ours), listing.norm(theirs), autojunk=False).ratio())


def show(unit: str) -> None:
    comparison, here = compare(unit), report.functions(unit)
    rvas = sorted(comparison.theirs.keys() & comparison.pairs.keys())
    differences = {rva: found for rva in rvas if (found := comparison.pair_at(rva).difference)}
    alone = [rva for rva in differences if here.get(comparison.title(rva), 0.0) == 100.0]
    print(f"[second-target] {unit}: {len(rvas) - len(differences)} of {len(rvas)} functions are the same, "
          f"{len(alone)} only with Complete's own compiler")
    print("  address      here   there  code   function: what" if differences else "", end="\n" if differences else "")
    for rva, found in differences.items():
        score = here.get(comparison.title(rva))
        there, what = explain(comparison, rva, found)
        print(f"  {rva + comparison.image.base:#x}  {status.percent(score) if score is not None else '-':>6}  {status.percent(there):>6}"
              f"  {paired()[rva]['code']:<5}  {comparison.title(rva)}: {what}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 second-target", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="+")
    parser.add_argument("--editor", action="store_true", help="the pairs of config/retail/editor-pairs.tsv, against the campaign editor")
    parser.add_argument("--find", action="store_true", help="with --editor: rows for functions that the editor has and the table has not")
    parser.add_argument("--order", action="store_true", help="with --editor: our functions that stand in another place there")
    args = parser.parse_args(argv)
    units = args.unit
    if strangers := [unit for unit in units if unit not in sources()]:
        raise SystemExit(f"[second-target] config/units.toml has no unit {', '.join(strangers)}")
    if len(units) > hold.MANY:
        raise SystemExit(f"[second-target] {len(units)} units: name at most {hold.MANY}")
    if args.editor:
        for unit in units:
            editor_order.show(unit) if args.order else editor_target.show(unit, args.find)
        return 0
    second_program.refresh()
    build.make(units)
    for unit in units:
        show(unit)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
