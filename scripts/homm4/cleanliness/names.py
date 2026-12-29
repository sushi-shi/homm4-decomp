"""homm4.cleanliness.names - which names of the source are ours, and what somebody decided about each.

  homm4 name-review              how many names of each kind the original proves, how many are ours, and how many of these have a verdict
  homm4 name-review NAME...      what is known about these names, by their last part
  homm4 name-review --proven [KIND]  the names that are proven, each with what proves it
  homm4 name-review --write      the names that are ours into config/reviews/name-review.tsv, the sums into docs/cleanup/name-review.md
  homm4 --image editor name-review   the same for the campaign editor's own files, with config/reviews/editor/name-review.tsv

    build/shared/debt/ (scan.py)    every declaration -----------+
    config/symbols/*.tsv            the names of the debug map --+-->  a name that no witness has, with the best hint there is
    heroes4.exe, campaign_editor.exe   their type information ---+                                   |
    the table as it was: verdict and why, written by hand ---------------------------------------->  the table

    hint                 meaning
    map                  the debug map has this function; that it belongs to this address is a proposal (tier C)
    proposed B, C        homm4-symbols gives this function to the address, without a name in the debug map
    as t_y::x            a witness has the last part of the name in another class, for a function in that one only
    as in army           the debug map has a constant or variable of this name in another unit
    get_x, is_x, set_x   the debug map has this getter or setter in the class of the member m_x
    text: X              the last part of an enumerator is a text of the source, most often the keyword of a table
    key: X               the name of a text says what its key says
    -                    none

A name is proven if a witness has it for the same kind of thing in the same place: a type by the classes around it, a function by its
class and name. A base of the class will do, and for a virtual function any class derived from the one that has it first, because an
override has the name of what it replaces; so will a class of Windows or of a library. The namespace of a file does not count, because
classes moved. The game's map proves no free function or variable of the editor, and a constant of a source only in its own unit. A
value or a member is proven if an assert of the debug build quotes it, and no other class that this unit sees has one of this name.
Constructors, destructors and operators have no names of their own, and what a macro of MFC declares is no name of the source.
Parameters and locals are not listed: all of them are ours that no assert quotes.

The columns `verdict` and `why` belong to whoever judges a name, and --write keeps them:

    keep            the name says what the thing does; why: the writer or reader that shows it
    native          a witness that this command does not know has the name; why: which
    rename NEW      the name is wrong; why: what the thing does. The row goes with the old name
    unresolved      why: what would settle it
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
from collections import Counter, defaultdict
from collections.abc import Iterator
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.census import rtti
from homm4.cleanliness import debt, scan
from homm4.core import image, tables, tsv, undname
from homm4.core.pe import Pe
from homm4.core.project import ROOT

TABLE = ROOT / image.path("config/reviews/name-review.tsv")
PAGE = ROOT / "docs/cleanup/name-review.md"
START, END = (f"<!-- names{'' if image.IS_GAME else f' of the {image.KEY}'}:{what} -->" for what in ("start", "end"))
#: The debug map is one of the game. It proves what the editor shares or derives from.
SYMBOLS = ROOT / "config/symbols"
KINDS = {"function": "functions", "class": "classes", "enum": "enumerations", "enumerator": "values of enumerations",
         "constant": "constants and tables", "variable": "global variables", "member": "members"}
VERDICT = re.compile(r"keep|native|unresolved|rename \w+")
CLAIM = re.compile(r"\s*VA\(0x([0-9a-f]+)", re.I)
MAP = "the debug map"


class Name(NamedTuple):
    kind: str
    name: str               # with its class; `-` stands for an unnamed namespace
    file: str
    line: int
    proof: str              # what proves it, "" if nothing does
    hint: str               # for one of ours the best there is, or `-`


class Verdict(NamedTuple):
    text: str
    why: str


def last(name: str) -> str:
    return re.sub(r"<.*>", "", name).rpartition("::")[2]


def owner(name: str) -> str:
    """The class. Empty for what belongs to no class, also in an unnamed namespace."""
    return re.sub(r"<.*?>", "", name).rpartition("::")[0].rpartition("::")[2].strip("-")


# the witnesses --------------------------------------------------------------------------------------------------------
#
#   ?get@t_window@?%C:\work\game\army.cpp12800252@@QBE?AW4t_state@1@XZ       decorated; a digit means an earlier part once more
#   enum t_window::t_state  t_window::get(void) const                          written out by llvm-undname, without the namespace of
#                                                                              the file: a class may have moved between 2002 and Complete


def pieces(text: str) -> Iterator[str]:
    """The text without its template arguments, and each list of arguments by itself: a<b<c>, d> gives c; b, d; a."""
    text = re.sub(r"operator(->\*?|<<=?|>>=?|<=?|>=?)", "operator", text)
    while match := re.search(r"<([^<>]*)>", text):
        yield match[1]
        text = text[:match.start()] + text[match.end():]
    yield text


class Witness(NamedTuple):
    """Name -> who has it. A name stands there with the classes around it, `t_window::t_state`."""
    types: dict[str, str]
    functions: dict[str, str]
    variables: dict[str, str]
    cut: dict[str, str]             # types in names that are cut off: only their last part


@cache
def witness() -> Witness:
    found = Witness({}, {}, {}, {})
    symbols = sorted({row["name"] for table in ("functions", "data", "shapes", "places", "variables")
                      for row in tsv.read(SYMBOLS / f"{table}.tsv") if row.get("kind") != "assert" and row["name"].startswith("?")})
    texts = [(MAP, name, text) for name, text in zip(symbols, undname.whole(symbols))]
    for pin in image.pins().values():
        classes = sorted(set(rtti.Types(Pe(ROOT / pin["path"])).names.values()))
        who = f"the type information of {Path(pin['path']).name}"
        texts += [(who, name, text) for name, text in zip(classes, undname.whole([f".?AV{name}" for name in classes]))]
    for who, decorated, text in texts:
        for piece in pieces(text):
            for path in re.findall(r"\b(?:class|struct|union|enum) (\w+(?:::\w+)*)", piece):
                around(found.types, path, who)
        if not text:
            for name in re.findall(r"(?:(?<![A-Za-z_])|(?<=[UVT]))(t_\w+)@", decorated):
                found.cut.setdefault(name, who)
    for decorated, text in zip(symbols, undname.whole(symbols, "--no-return-type", "--no-variable-type")):
        *_, text = pieces(text)
        if match := re.match(r"(?:static |virtual |const )*((?:\w+::)*)(~?\w+)(\(?)", text):
            (found.functions if match[3] else found.variables).setdefault(match[1] + match[2], MAP)
            if match[3]:
                found.functions.setdefault(inside(match[1] + match[2]), MAP)
            around(found.types, match[1].removesuffix("::"), MAP)
        elif match := re.match(r"\?(\w+)@", decorated):         # a static of a function, whose name has the whole function in it
            found.variables.setdefault(match[1], MAP)
    return found


def around(types: dict[str, str], path: str, who: str) -> None:
    """The type and the classes around it."""
    parts = path.split("::")
    for count in range(1, len(parts) + 1):
        types.setdefault("::".join(parts[:count]), who)


def plain(name: str) -> str:
    """A name of the source as the witnesses have it."""
    return re.sub(r"<.*?>", "", name).replace("-::", "")


def inside(name: str) -> str:
    """The name of a function without its namespace, which begins with a small letter and is one of a file: draw_terrain_details::."""
    return re.sub(r"^(?:(?!t_)[a-z]\w*::)+", "", plain(name))


@cache
def by_last(kind: str) -> dict[str, list[str]]:
    found = defaultdict(list)
    for path in getattr(witness(), kind):
        found[path.rpartition("::")[2]].append(path)
    return found


def type_(name: str) -> tuple[str, str]:
    """(what proves a class or an enumeration, the hint)"""
    if name.startswith("std::"):
        return "the C++ library", ""
    if who := witness().types.get(plain(name)) or witness().cut.get(last(name)):
        return who, ""
    return "", next((f"as {path}" for path in by_last("types").get(last(name), ())), "-")


@cache
def quoted() -> dict[str, set[str]]:
    """Name -> the units whose asserts have it. The map cuts a text after 32 characters, and the last word with it."""
    source, found = {**scan.units(), **{path.stem: path for path in scan.units().values()}}, defaultdict(set)
    for row in tsv.read(SYMBOLS / "variables.tsv"):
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


class Families:
    """The bases of each class, by the head of its definition: `class t_town : public t_abstract_town , ... {`. A base is known by the
    last part of its name."""

    def __init__(self, classes: list[tuple], virtual: set[str]):
        self.bases, self.of_last, self.below = defaultdict(set), defaultdict(set), defaultdict(set)
        self.virtual = {f"{owner(name)}::{last(name)}" for name in virtual}
        for name, text, *_ in classes:
            head = re.sub(r"<.*?>", "", text.partition("{")[0]).partition(" : ")[2]
            words = set(re.findall(r"\w+", head)) - {"public", "protected", "private", "virtual"}
            self.bases[re.sub(r"<.*?>", "", name)] |= words
            self.of_last[last(name)] |= words
        for name in self.bases:
            for base in self.above(name):
                self.below[base].add(last(name))

    def above(self, class_: str) -> list[str]:
        """All bases of a class, which has its whole name."""
        found = sorted(self.bases[class_])
        for base in found:                  # grows while it runs
            found += sorted(self.of_last[base] - set(found))
        return found

    def relatives(self, class_: str, function_: str) -> Iterator[tuple[str, str]]:
        """The classes in which a function of this name is the same one: the bases, and what overrides it beside or below the class."""
        above = self.above(class_)
        yield from (("the base", base) for base in above)
        for base in (*above, last(class_)):
            if f"{base}::{function_}" in self.virtual:
                yield from (("another derived class", other) for other in sorted(self.below[base]))


@cache
def of_mfc() -> dict[int, tuple[str, str]]:
    """Address in the editor -> the class and function of MFC that have this slot of the virtual table, by MFC's own table."""
    rows = [] if image.IS_GAME else tsv.read(tables.SYMBOLS / "functions.tsv")
    return {int(row["rva"], 16): match.groups() for row in rows if (match := re.search(r"(\w+)'s (\w+) by MFC's table", row["proof"]))}


def function(name: str, file: str, line: int, families: Families, library: str) -> tuple[str, str]:
    """An override has the name of what it replaces, so a relative of the class will do. A free function of the editor is not one of the
    game."""
    class_, address = plain(name).rpartition("::")[0], claim(file, line)
    if library or address in of_mfc() and of_mfc()[address][1] == last(name):
        return library or f"MFC: {of_mfc()[address][0]} has it", ""
    there = tables.names().get(address) if image.IS_GAME and address is not None else None
    proof = MAP if inside(name) in witness().functions and (image.IS_GAME or owner(name)) else ""
    if not proof and class_:
        relatives = families.relatives(re.sub(r"<.*?>", "", name).rpartition("::")[0], last(name))
        proof = next((f"{MAP}, in {what} {other}" for what, other in relatives if f"{other}::{last(name)}" in methods()), "")
    if proof:
        return ("", "map") if there is not None and there.tier not in "AB" else (proof, "")
    if there is not None and re.search(rf"\b{last(name)}\(", there.name):
        return "", f"proposed {there.tier}"
    paths = by_last("functions").get(last(name), ())
    return "", f"as {paths[0]}" if len(paths) == 1 else "-"


@cache
def methods() -> set[str]:
    """`class::function` of the debug map, by the last part of the class alone."""
    return {"::".join(path.split("::")[-2:]) for path in witness().functions}


def member(name: str, alone: bool) -> tuple[str, str]:
    if alone:
        return "an assert of the debug build", ""
    plain = last(name).removeprefix("m_")
    return "", next((f"{how}{plain}" for how in ("get_", "is_", "has_", "", "set_") if f"{owner(name)}::{how}{plain}" in methods()), "-")


@cache
def literals() -> set[str]:
    return {re.sub(r"[ .]", "_", text.lower()) for source in scan.texts().values() for text in re.findall(r'"([\w. ]{3,40})"', source)}


def enumerators(values: list[str], file: str) -> dict[str, tuple[str, str]]:
    """The part that all values have in common names the enumeration, the rest the value."""
    start = os.path.commonprefix(values).rpartition("_")[0] + "_" if len(values) > 1 else "k_"
    return {value: ("an assert of the debug build", "") if seen(value, file) else (MAP, "") if value in by_last("variables") else
            ("", f"text: {value[len(start):]}" if value[len(start):] in literals() else "-") for value in values}


@cache
def homes() -> dict[str, set[str]]:
    """Constant or variable of no class -> the units of the debug build that have one of this name."""
    found = defaultdict(set)
    for row in tsv.read(SYMBOLS / "variables.tsv") + tsv.read(SYMBOLS / "places.tsv"):
        if row.get("kind") != "assert" and (match := re.match(r"\?(\w+)@(?:\?[^@]*@)?@", row["name"])):
            found[match[1]].add(row["unit"])
    return found


def variable(name: str, file: str, text: str) -> tuple[str, str]:
    """Many sources have a k_version of their own, so the unit counts; a header has no unit. `text` is what follows the name of a constant:
    ( "gathering_storm" ). Its key has the words of the name, or the name those of the key."""
    units = homes().get(last(name), set())
    own = {Path(file).stem, *(unit for unit, path in scan.units().items() if path == ROOT / file)}
    if plain(name) in witness().variables and (owner(name) or image.IS_GAME and (file.endswith(".h") or units & own)):
        return MAP, ""
    if len(keys := re.findall(r'"([\w.%]+)"', text)) == 1:
        ours = set(last(name).lower().split("_")) - {"k", "g", "s", "text", "str", "fmt", "format", "name", "names", ""}
        key = set(re.split(r"[\W_]+", keys[0].lower())) - {""}
        if ours and key and (ours <= key or key <= ours):
            return "", f"key: {keys[0]}"
    return "", f"as in {min(units)}" if units and not owner(name) else "-"


def every() -> list[Name]:
    records = scan.gather(list(scan.units()))[1]
    found: dict[tuple, Name] = {}

    def add(kind: str, name: str, file: str, line: int, known: tuple[str, str]) -> None:
        # A static member stands in its class and in the source: one name.
        found.setdefault((kind, name, file if name.startswith("-") or "::" not in name else ""), Name(kind, name, file, line, *known))

    # What a macro of a library declares, as DECLARE_DYNAMIC does, stands nowhere in the source.
    text = {word for source in scan.texts().values() for word in re.findall(r"\w+", source)}
    families = Families(records["class"], {name for name, *_ in records["virtual"]})
    library = {name: f"{base} declares it" for name, base, *_ in records["library"]}
    defined = {name for name, *_ in records["function"] + records["variable"]}
    declared = {kind: [row for row in records[f"declared {kind}"] if row[0] not in defined] for kind in ("function", "variable")}
    for name, _, file, line in records["function"] + declared["function"]:
        if last(name) not in ("", owner(name)) and not re.match(r"~|operator\b", last(name)) and last(name) in text:
            add("function", name, file, line, function(name, file, line, families, library.get(name, "")))
    for name, _, file, line in records["class"]:
        add("class", re.sub(r"<.*>", "", name), file, line, type_(name))
    for name, values, file, line in records["enum"]:
        if name != "-":
            add("enum", name, file, line, type_(name))
        for value, known in enumerators([value for value, _ in json.loads(values)], file).items():
            add("enumerator", f"{name}::{value}", file, line, known)
    values = {(name, file, line): value for name, value, file, line in records["constant"]}
    for name, _, file, line in sorted(records["variable"], key=lambda row: not row[2].endswith(".h")) + declared["variable"]:
        if last(name) in text:
            known = variable(name, file, values.get((name, file, line), ""))
            add("constant" if last(name).startswith("k_") else "variable", name, file, line, known)
    readers = defaultdict(list)         # (name, a source with an assert that has it) -> the classes that it sees with this member
    for name, _, file, _ in records["member"]:
        for path in seen(name, file):
            readers[last(name), path].append(name)
    alone = {classes[0] for classes in readers.values() if len(set(classes)) == 1}
    for name, _, file, line in records["member"]:
        add("member", name, file, line, member(name, name in alone))
    return sorted(found.values(), key=lambda name: (list(KINDS).index(name.kind), name.file, name.name))


# the table ------------------------------------------------------------------------------------------------------------


def verdicts() -> dict[tuple[str, str, str], Verdict]:
    """(kind, name, file) -> what somebody wrote behind it."""
    found = {}
    for row in tables.rows(TABLE):
        if row["verdict"]:
            if not VERDICT.fullmatch(row["verdict"]) or not row["why"]:
                raise SystemExit(f"[names] {TABLE.relative_to(ROOT)}: {row['kind']} {row['name']}: the verdict is keep, native, "
                                 f"unresolved or rename NEW, and has a reason; this one is {row['verdict']!r}, {row['why']!r}")
            found[row["kind"], row["name"], row["file"]] = Verdict(row["verdict"], row["why"])
    return found


def table(names: list[Name]) -> tuple[list[tuple], list[str]]:
    """The rows with the verdicts that they had, and a line for each verdict whose name is gone without having been renamed."""
    old, there = verdicts(), {(name.kind, last(name.name)) for name in names}
    here = {(name.kind, name.name, name.file) for name in names}
    moved = defaultdict(list)               # verdicts on a name that its file no longer has
    for key in old:
        if key not in here:
            moved[key[:2]].append(key)
    rows, used = [], set()
    for name in names:
        if name.proof:
            continue
        key = (name.kind, name.name, name.file)
        if key not in old and len(moved[key[:2]]) == 1:         # the file has another name now, or the thing stands in another one
            key, = moved[key[:2]]
        used.add(key)
        rows.append((name.kind, name.name, name.file, name.hint, *old.get(key, Verdict("", ""))))
    proven = {(name.kind, name.name) for name in names if name.proof}
    gone = [f"{file}: {kind} {name} is {'proven now' if (kind, name) in proven else 'gone'}, its verdict was: {verdict.text}: {verdict.why}"
            for (kind, name, file), verdict in old.items()
            if (kind, name, file) not in used and (kind, verdict.text.removeprefix("rename ")) not in there]
    return rows, gone


def sums(names: list[Name], rows: list[tuple]) -> str:
    judged = Counter(row[0] for row in rows if row[4])
    lines = ["| Kind | All | Proven | Ours, with a hint | Ours, without | Of ours, judged |", "| --- | ---: | ---: | ---: | ---: | ---: |"]
    for kind, text in KINDS.items():
        count = Counter("proven" if name.proof else "none" if name.hint == "-" else "hint" for name in names if name.kind == kind)
        lines.append(f"| {text} | {count.total():,} | {count['proven']:,} | {count['hint']:,} | {count['none']:,} | {judged[kind]:,} |")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog=f"{image.command()} name-review", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", nargs="*")
    parser.add_argument("--proven", nargs="?", const="", choices=("", *KINDS), metavar="KIND", help=f"one of {', '.join(KINDS)}")
    parser.add_argument("--write", action="store_true", help=f"write {TABLE.relative_to(ROOT)} and the sums in {PAGE.relative_to(ROOT)}")
    args = parser.parse_args(argv)
    names = every()
    rows, gone = table(names)
    if args.proven is not None:
        for name in names:
            if name.proof and args.proven in ("", name.kind):
                print(f"{name.file}:{name.line}: {name.kind} {name.name}: {name.proof}")
        return 0
    known = {row[:3]: row[4:] for row in rows}
    for wanted in args.name:
        found = [name for name in names if last(name.name) == last(wanted) and name.name.endswith(wanted)]
        for name in found:
            verdict = Verdict(*known.get((name.kind, name.name, name.file), ("", "")))
            print(f"{name.file}:{name.line}: {name.kind} {name.name}: " + (f"proven by {name.proof}" if name.proof else f"ours, {name.hint}")
                  + (f"; {verdict.text}: {verdict.why}" if verdict.text else ""))
        if not found:
            print(f"{wanted}: no declaration")
    if args.name:
        return 0
    print(sums(names, rows))
    for line in gone:
        print(f"[names] {line}", file=sys.stderr)
    if args.write:
        banner = (f"Written by `{image.command()} name-review --write`: the names that no witness of the original has,\n"
                  "docs/cleanup/name-review.md. Only `verdict` and `why` are written by hand, and the command keeps them.\n"
                  "verdict: keep, native, unresolved, rename NEW. Empty: nobody has judged the name.")
        tsv.write(TABLE, ["kind", "name", "file", "hint", "verdict", "why"], rows, banner)
        text = PAGE.read_text()
        if START not in text or END not in text:
            raise SystemExit(f"[names] {PAGE.relative_to(ROOT)} has no place for the sums: {START} and {END}")
        head, _, rest = text.partition(START)
        tsv.write_if_changed(PAGE, f"{head}{START}\n{sums(names, rows)}\n{END}{rest.partition(END)[2]}".encode())
        print(f"[names] {TABLE.relative_to(ROOT)}: {len(rows):,} names")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
