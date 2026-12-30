"""homm4.cleanliness.enums - one row for each enumeration, with what proves it and what somebody decided about it.

  homm4 enums                    how many there are, how many a witness names, and how many have a verdict
  homm4 enums NAME...            the rows of these enumerations, by the last part of the name or by one of the values
  homm4 enums --open             the rows without a verdict, then the places without one (below)
  homm4 enums --write            the rows into config/reviews/enums.tsv, the places into config/reviews/value-places.tsv; with
                                 --image editor into config/reviews/editor/

By value, over all enumerators, constants, macros and bare numbers (enum_values.py):

  homm4 enums --by-value         each value with its names, and how often it stands as a bare number
  homm4 enums --value N          the same for one value, with every place; may be given again
  homm4 enums --duplicates       only the values that have names in two domains
  homm4 enums --cross-file       the members, parameters, results, variables and arrays that get one value in two files or more, as a
                                 bare number or by names of two domains
  homm4 enums --mixed            of these the ones where a bare number stands and a name is there for it
  homm4 enums --min-files N      so many files instead of two; with 1 also what stands in one file
  homm4 enums --place TEXT       the places with this text in their name, `m_modal_result`
  ... --open                     of the places only those without a verdict; without --open they come first
  ... --summary                  the counts alone; --json: everything

    build/shared/debt/ (scan.py)    every enumeration with its values --+
    names.py                        what proves the name of its type  --+--> config/reviews/enums.tsv
    the table as it was: verdict and why, written by hand --------------+

    enum       the type with the classes around it; an enumeration without a name is called after its first value: t_font::{k_width},
               and the second one of a file with the same name t_font::{k_width}#2
    values     name=number; without numbers where all are zero, which is what clang says of one that depends on a template
    proof      who has the name of the type: the debug map, the type information of a program, `ours`, or `no name`
    leads      what a reader should ask, found by comparing words. None of it proves anything

The columns `verdict` and `why` are written by hand, and --write keeps them. If the values of a block change afterwards, its verdict
becomes `check`, which counts as none, and `why` says what it was:

    canonical        this is the block for its quantity; others use it
    retain           it stays beside a block that looks alike, or as it is, although a lead speaks against it
    reuse ENUM       its values belong to that enumeration, or to a constant; the row goes with the block
    constant         not a kind of thing but a number with a name
    unresolved       why: what would settle it

As in homm3 (`homm3 enums`), equal numbers are a lead and no proof: two blocks are one only if the same code makes and reads both.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.cleanliness import debt, enum_values, names, scan
from homm4.core import image, tables, tsv
from homm4.core.project import ROOT

TABLE = ROOT / image.path("config/reviews/enums.tsv")
VERDICT = re.compile(r"canonical|retain|constant|unresolved|check|reuse [\w:{}#-]+")
UNDECIDED = enum_values.UNDECIDED
OURS, NAMELESS = "ours", "no name"
#: Another block has so many of the words of this one, or this one so many of its.
ALIKE = 0.5


class Block(NamedTuple):
    file: str
    line: int
    name: str
    values: tuple[tuple[str, int], ...]
    proof: str
    leads: str

    def spelled(self) -> str:
        known = any(number for _, number in self.values)
        return " ".join(f"{name}={number}" if known else name for name, number in self.values)


@cache
def uses() -> Counter:
    """How often each word stands in the code of both programs."""
    folders = [ROOT / top / program for top in ("src", "include") for program in ("game", "campaign_editor")]
    texts = (path.read_text("latin-1") for folder in folders for path in folder.iterdir() if path.suffix in (".cpp", ".h"))
    return Counter(word for text in texts for word in re.findall(r"\w+", re.sub(r"//[^\n]*", "", text)))


def questions(name: str, values: list[tuple[str, int]], others: list[tuple[str, str, set[str]]], known: dict[str, tuple[str, str]]) -> str:
    """`others` are all blocks as (file, name, words), `known` is what names.enumerators says about the values."""
    found, words = [], debt.words(json.dumps(values))
    if "{" in name:
        if len(values) > 2:
            found.append("several values without a type")
    elif uses()[name.rpartition("::")[2]] < 2:
        found.append("nothing has this type")
    if len(values) == 1:
        found.append("one value")
    if unused := [value for value, _ in values if uses()[value] < 2]:
        found.append(f"{len(unused)} of {len(values)} values unused")
    if numbered := [value for value, _ in values if re.fullmatch(r"\d+", value.rpartition("_")[2])]:
        found.append(f"{len(numbered)} of {len(values)} values only numbered")
    if texts := sum(hint.startswith("text:") for _, hint in known.values()):
        found.append(f"{texts} of {len(values)} values are texts of the source")
    alike = [(len(words & more), f"{Path(file).name}:{other}") for file, other, more in others
             if other != name and len(words & more) > 1 and len(words & more) >= ALIKE * min(len(words), len(more))]
    found += [f"{count} words as in {place}" for count, place in sorted(alike, reverse=True)[:3]]
    return "; ".join(found)


def every() -> list[Block]:
    records = scan.gather(list(scan.units()))[1]
    around = {(file, line): owner for owner, _, file, line in records["enum without a name"]}
    rows, count = {}, Counter()
    for name, values, file, line in sorted(records["enum"], key=lambda row: row[2:]):
        values = [(value, number) for value, number in json.loads(values)]
        owner = around.get((file, line), "")
        name = f"{owner}{'::' if owner else ''}{{{values[0][0]}}}" if name == "-" else name
        count[file, name] += 1
        rows[file, line] = (name if count[file, name] == 1 else f"{name}#{count[file, name]}", values)
    others = [(file, name, debt.words(json.dumps(values))) for (file, _), (name, values) in rows.items()]
    found = []
    for (file, line), (name, values) in sorted(rows.items()):
        proof = NAMELESS if "{" in name else names.type_(name)[0] or OURS
        known = names.enumerators([value for value, _ in values], file)
        found.append(Block(file, line, name, tuple(values), proof, questions(name, values, others, known)))
    return found


def reviewed(blocks: list[Block]) -> tuple[list[tuple], list[str]]:
    """The rows of the table, and a line for each verdict that lost its block or whose block changed."""
    rows = tables.rows(TABLE)
    for row in rows:
        if row["verdict"] and not (VERDICT.fullmatch(row["verdict"]) and row["why"]):
            raise SystemExit(f"[enums] {TABLE.relative_to(ROOT)}: {row['enum']}: the verdict is canonical, retain, constant, unresolved or "
                             f"reuse ENUM, and has a reason; this one is {row['verdict']!r}, {row['why']!r}")
    old, found, lines = {(row["file"], row["enum"]): row for row in rows}, [], []
    here = {(block.file, block.name) for block in blocks}
    for block in blocks:
        row = old.pop((block.file, block.name), None)
        moved = [key for key in old if key[1] == block.name and key not in here]
        if row is None and len(moved) == 1:                     # it stands in another file now
            row = old.pop(moved[0])
        verdict, why = (row["verdict"], row["why"]) if row else ("", "")
        if verdict not in UNDECIDED and row["values"] != block.spelled():
            verdict, why = "check", f"The values changed; it was {verdict}: {why}"
            lines.append(f"{block.file}: {block.name}: {why}")
        found.append((block.file, block.name, block.spelled(), block.proof, block.leads or "-", verdict, why))
    there = {block.name for block in blocks}
    lines += [f"{file}: {name} is gone; its verdict was {row['verdict']}: {row['why']}" for (file, name), row in old.items()
              if row["verdict"] and row["verdict"].removeprefix("reuse ") not in there]
    return found, lines


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog=f"{image.command()} enums", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", nargs="*")
    parser.add_argument("--open", action="store_true")
    parser.add_argument("--write", action="store_true", help=f"write {TABLE.relative_to(ROOT)} and {enum_values.TABLE.name} beside it")
    by_value = parser.add_argument_group("by value")
    by_value.add_argument("--by-value", action="store_true")
    by_value.add_argument("--value", action="append", type=lambda text: int(text, 0), metavar="N")
    for option in ("--duplicates", "--cross-file", "--mixed"):
        by_value.add_argument(option, action="store_true")
    by_value.add_argument("--min-files", type=int, metavar="N")
    by_value.add_argument("--place", metavar="TEXT")
    for option in ("--summary", "--json"):
        by_value.add_argument(option, action="store_true")
    args = parser.parse_args(argv)
    if args.by_value or args.value or args.duplicates or args.cross_file or args.mixed or args.place or args.min_files is not None:
        return enum_values.run(args)
    blocks = every()
    rows, lines = reviewed(blocks)
    for wanted in args.name:
        found = [row for row in rows if row[1].rpartition("::")[2] == wanted.rpartition("::")[2] or re.search(rf"\b{wanted}\b", row[2])]
        for file, name, values, proof, leads, verdict, why in found:
            print(f"{file}: {name}: {proof}\n    {values}\n    leads: {leads}" + (f"\n    {verdict}: {why}" if verdict else ""))
        if not found:
            print(f"{wanted}: no enumeration")
    if args.open:
        for file, name, _, proof, leads, verdict, _ in rows:
            if verdict in UNDECIDED:
                print(f"{file}: {name}: {proof}; {leads}")
        enum_values.open_places()
    for line in lines:
        print(f"[enums] {line}", file=sys.stderr)
    if args.write:
        banner = (f"Written by `{image.command()} enums --write`: every enumeration, docs/cleanup/enums-constants.md.\n"
                  "Only `verdict` and `why` are written by hand, and the command keeps them. verdict: canonical, retain, constant,\n"
                  "unresolved, reuse ENUM. Empty: nobody has decided. `check`: the values changed after the verdict.")
        tsv.write(TABLE, ["file", "enum", "values", "proof", "leads", "verdict", "why"], rows, banner)
        enum_values.rewrite()
    if not args.name and not args.open:
        proofs = Counter(block.proof if block.proof in (OURS, NAMELESS) else "proven" for block in blocks)
        judged = sum(row[5] not in UNDECIDED for row in rows)
        print(f"[enums] {len(rows)} enumerations with {sum(len(block.values) for block in blocks):,} values: {proofs['proven']} have a proven "
              f"name, {proofs[OURS]} one of ours, {proofs[NAMELESS]} none; {judged} have a verdict")
    return bool(lines) and not args.write


if __name__ == "__main__":
    raise SystemExit(main())
