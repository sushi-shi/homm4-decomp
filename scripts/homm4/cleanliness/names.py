"""homm4.cleanliness.names - which names of the source are ours.

  homm4 name-review              how many names of each kind the original proves, and how many are ours
  homm4 name-review NAME...      what is known about these names, by their last part
  homm4 name-review --write      the names that are ours into config/reviews/name-review.tsv, the sums into docs/cleanup/name-review.md

    build/shared/debt/ (scan.py)    every declaration --+
                                                        +-->  a name that no witness has, with the best hint there is
    config/symbols/*.tsv            the witnesses ------+

    hint                 meaning
    map                  the debug map has this function; that it belongs to this address is a proposal (tier C)
    get_x, is_x, set_x   the debug map has this getter or setter in the class of the member m_x
    text: X              the last part of an enumerator is a text of the source, most often the keyword of a table
    -                    none

A name is proven if the debug map has it for the same kind of thing: a function by its class, or a base of it, and name, a type and a
variable by the name. A value or a member is proven if an assert of the debug build quotes it, and no other class that this unit sees
has one of this name. Constructors, destructors and operators have no names of their own. Parameters and locals are not listed: all of
them are ours that no assert quotes.
"""
from __future__ import annotations

import argparse
import json
import os
import re
from collections import Counter, defaultdict
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.cleanliness import debt, scan
from homm4.core import tables, tsv
from homm4.core.project import ROOT

TABLE = ROOT / "config/reviews/name-review.tsv"
PAGE = ROOT / "docs/cleanup/name-review.md"
START, END = "<!-- names:start -->", "<!-- names:end -->"
KINDS = {"function": "functions", "class": "classes", "enum": "enumerations", "enumerator": "values of enumerations",
         "constant": "constants and tables", "variable": "global variables", "member": "members"}
CLAIM = re.compile(r"\s*VA\(0x([0-9a-f]+)", re.I)


class Name(NamedTuple):
    kind: str
    name: str               # with its class; `-` stands for an unnamed namespace
    file: str
    line: int
    hint: str | None        # None: proven


def last(name: str) -> str:
    return re.sub(r"<.*>", "", name).rpartition("::")[2]


def owner(name: str) -> str:
    """The class. Empty for what belongs to no class, also in an unnamed namespace."""
    return re.sub(r"<.*?>", "", name).rpartition("::")[0].rpartition("::")[2].strip("-")


@cache
def decorated() -> list[str]:
    """Every name of the debug build and of Complete's type information."""
    return [row["name"] for table in ("functions", "data", "shapes", "places", "variables")
            for row in tsv.read(tables.SYMBOLS / f"{table}.tsv") if row.get("kind") != "assert"]


@cache
def types() -> set[str]:
    return {name for text in decorated() for name in re.findall(r"(?:(?<![a-z_])|(?<=W4))(t_\w+)@|(?<=[UVT@4])([A-Za-z]\w+)@@", text)
            for name in name if name}


@cache
def variables() -> set[str]:
    return {match[1] for text in decorated() if (match := re.match(r"\?(\w+)@", text))}


@cache
def quoted() -> dict[str, set[str]]:
    """Name -> the units whose asserts have it. The map cuts a text after 32 characters, and the last word with it."""
    source, found = {**scan.units(), **{path.stem: path for path in scan.units().values()}}, defaultdict(set)
    for row in tsv.read(tables.SYMBOLS / "variables.tsv"):
        if row["kind"] == "assert" and row["unit"] in source:
            for word in re.findall(r"\w+", re.sub(r"\w*\.\.\.$", "", row["name"])):
                found[word].add(source[row["unit"]])
    return found


def seen(name: str, file: str) -> set[Path]:
    """The sources that read this file and have an assert with the name."""
    return {path for path in quoted().get(last(name), ()) if ROOT / file in (path, *scan.closure(path))}


@cache
def claim(file: str, line: int) -> int | None:
    """The address above a definition: `VA(...)`, then its head, which can take several lines."""
    lines = scan.texts()[ROOT / file].split("\n")
    for at in range(line - 2, max(line - 8, -1), -1):
        if match := CLAIM.match(lines[at]):
            return int(match[1], 16) - 0x400000
        if not lines[at].strip() or re.search(r"[;{}]\s*$", lines[at]):
            return None
    return None


def families(classes: list[tuple]) -> dict[str, list[str]]:
    """Class -> itself and all its bases, by the head of each class: `class t_town : public t_abstract_town , ... {`."""
    bases = defaultdict(set)
    for name, text, *_ in classes:
        head = re.sub(r"<.*?>", "", text.partition("{")[0]).partition(" : ")[2]
        bases[last(name)].update(word for word in re.findall(r"\w+", head) if word not in ("public", "protected", "private", "virtual"))
    found = {}
    for name in bases:
        found[name] = [name]
        for base in found[name]:            # grows while it runs
            found[name] += bases.get(base, set()) - set(found[name])
    return found


def function(name: str, file: str, line: int, family: list[str]) -> str | None:
    """A function that the debug map has only in a base class is proven too: an override has the name of what it replaces."""
    has = any(f"{class_}::{last(name)}" in debt.known() for class_ in family) if owner(name) else last(name) in variables()
    if not has:
        return "-"
    there = tables.names().get(claim(file, line)) if claim(file, line) is not None else None
    return "map" if there is not None and there.tier not in "AB" else None


def member(name: str, alone: bool) -> str | None:
    if alone:
        return None
    plain = last(name).removeprefix("m_")
    return next((f"{how}{plain}" for how in ("get_", "is_", "has_", "", "set_") if f"{owner(name)}::{how}{plain}" in debt.known()), "-")


@cache
def literals() -> set[str]:
    return {re.sub(r"[ .]", "_", text.lower()) for source in scan.texts().values() for text in re.findall(r'"([\w. ]{3,40})"', source)}


def enumerators(values: list[str], file: str) -> dict[str, str | None]:
    """The part that all values have in common names the enumeration, the rest the value."""
    start = os.path.commonprefix(values).rpartition("_")[0] + "_" if len(values) > 1 else "k_"
    return {value: None if seen(value, file) or value in variables() else
            f"text: {value[len(start):]}" if value[len(start):] in literals() else "-" for value in values}


def every() -> list[Name]:
    records = scan.gather(list(scan.units()))[1]
    found: dict[tuple, Name] = {}

    def add(kind: str, name: str, file: str, line: int, hint: str | None) -> None:
        # A static member stands in its class and in the source: one name.
        found.setdefault((kind, name, file if name.startswith("-") or "::" not in name else ""), Name(kind, name, file, line, hint))

    family = families(records["class"])
    for name, _, file, line in records["function"]:
        if last(name) not in ("", owner(name)) and not re.match(r"~|operator\b", last(name)):
            add("function", name, file, line, function(name, file, line, family.get(owner(name), [owner(name)])))
    for name, _, file, line in records["class"]:
        add("class", re.sub(r"<.*>", "", name), file, line, None if last(name) in types() else "-")
    for name, values, file, line in records["enum"]:
        if name != "-":
            add("enum", name, file, line, None if last(name) in types() else "-")
        for value, hint in enumerators([value for value, _ in json.loads(values)], file).items():
            add("enumerator", f"{name}::{value}", file, line, hint)
    for name, _, file, line in sorted(records["variable"], key=lambda row: not row[2].endswith(".h")):
        add("constant" if last(name).startswith("k_") else "variable", name, file, line, None if last(name) in variables() else "-")
    readers = defaultdict(list)         # (name, a source with an assert that has it) -> the classes that it sees with this member
    for name, _, file, _ in records["member"]:
        for path in seen(name, file):
            readers[last(name), path].append(name)
    alone = {classes[0] for classes in readers.values() if len(set(classes)) == 1}
    for name, _, file, line in records["member"]:
        add("member", name, file, line, member(name, name in alone))
    return sorted(found.values(), key=lambda name: (list(KINDS).index(name.kind), name.file, name.name))


def sums(names: list[Name]) -> str:
    lines = ["| Kind | All | Proven | Ours, with a hint | Ours, without |", "| --- | ---: | ---: | ---: | ---: |"]
    for kind, text in KINDS.items():
        count = Counter("proven" if name.hint is None else "none" if name.hint == "-" else "hint" for name in names if name.kind == kind)
        lines.append(f"| {text} | {count.total():,} | {count['proven']:,} | {count['hint']:,} | {count['none']:,} |")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 name-review", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", nargs="*")
    parser.add_argument("--write", action="store_true", help=f"write {TABLE.relative_to(ROOT)} and the sums in {PAGE.relative_to(ROOT)}")
    args = parser.parse_args(argv)
    names = every()
    for wanted in args.name:
        rows = [name for name in names if last(name.name) == last(wanted) and name.name.endswith(wanted)]
        for name in rows:
            print(f"{name.file}:{name.line}: {name.kind} {name.name}: " + ("proven" if name.hint is None else f"ours, {name.hint}"))
        if not rows:
            print(f"{wanted}: no declaration")
    if args.name:
        return 0
    print(sums(names))
    if args.write:
        ours = [(name.kind, name.name, name.file, name.hint) for name in names if name.hint is not None]
        banner = ("Written by `homm4 name-review --write`; do not edit. The names that no witness of the original has: "
                  "docs/cleanup/name-review.md.")
        tsv.write(TABLE, ["kind", "name", "file", "hint"], ours, banner)
        text = PAGE.read_text()
        head, _, rest = text.partition(START)
        tsv.write_if_changed(PAGE, f"{head}{START}\n{sums(names)}\n{END}{rest.partition(END)[2]}".encode())
        print(f"[names] {TABLE.relative_to(ROOT)}: {len(ours):,} names")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
