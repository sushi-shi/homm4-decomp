"""homm4.cleanliness.debt - what a reconstruction leaves in the source and its authors would not have written.

  homm4 debt [UNIT...]               one line for each kind: how many, in how many files; with units only their files
  homm4 debt --sites KIND[:DETAIL]   the places, `file:line  detail  text`; may be given again
  homm4 debt --kept KIND[:DETAIL]    the places that stay, each with the reason of its row in config/reviews/debt.tsv or with the comment
  homm4 debt --stale                 the rows of that table that keep nothing any more
  homm4 debt --files                 the files with the most of it
  homm4 debt --unread                the files that nobody has read whole as they are now, by config/reviews/files.tsv; the last line
                                     counts them
  homm4 debt --read FILE...          note in that table that these files were read whole in their present form
  homm4 debt --against FILE          the table beside one saved with --save FILE; --json prints it as JSON
  homm4 debt --write-readme          the table into docs/todos/reconstruction_debt.md
  homm4 --image editor debt          the editor's files and reviews, without the game's debug map

A count is a list to read, not a number of errors: a cast can be right, and a constant can stand in two files because the original
had it so. What was read and stays has a row in config/reviews/debt.tsv with the reason, and is not counted. Its kind can name a
detail as well, as in --sites.

Two comments keep a place without a row, and the table counts these apart: `Dead in retail (...)` at a local that nobody reads, and the
flag or the chosen form above a function, for what moves the inliner in it. A local that leaves nothing in the game needs the debug
build as its witness, so the heading keeps nothing in a unit or a function that this build does not have, and a row that cites it
keeps nothing in such a unit.

    build/shared/debt/ (scan.py), the texts, config/retail, docs/cleanup/levers.md, the debug objects  -->  this table, docs/todos/reconstruction_debt.md
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
from collections import Counter, defaultdict
from collections.abc import Callable
from fnmatch import fnmatchcase
from functools import cache
from pathlib import Path

from homm4.cleanliness import levers, scan
from homm4.core import image, tables, tsv
from homm4.core.project import ROOT

COMMAND = "homm4 debt" if image.IS_GAME else f"homm4 --image {image.KEY} debt"
REVIEWS = ROOT / image.path("config/reviews/debt.tsv")
READ = ROOT / image.path("config/reviews/files.tsv")
PAGE = ROOT / image.path("docs/todos/reconstruction_debt.md")
#: Kind -> what it means. The order is that of the table.
KINDS = {
    "flagged": f"a lever that makes its function exact, or a body of ours for a lost one; each has a row in {levers.PAGE.relative_to(ROOT)}",
    "chosen form": "a comment that says that one of several ordinary forms is chosen and not proven, for the match or among equals",
    "proven name": "a variable, class or assert of the debug build that no source has under this name",
    "call 2002 lacks": "an inline function that the debug build has first in a later object, or nowhere, and a sister of it here",
    "0 or 1 as bool": "a number where a bool is wanted",
    "true or false as number": "a bool where a number is wanted",
    "number for an enum": "a case or a comparison with a bare number although the other side is an enum",
    "enum kept as int": "a member, parameter, result or variable of a whole type that meets the values of one enum and of no other",
    "bare number": "3 or more, outside of constants, tables and enums",
    "needless cast": "to the type that the value has already, or a step of an enum without enum_add or enum_incr",
    "reinterpret_cast": "that no function or field of Windows or of a library asks for; from void* a static_cast does it",
    "const_cast": "takes `const` off",
    "C cast": "(type)x",
    "placeholder": "a declaration whose name says that its meaning is not known",
    "same class twice": "a class of this name with a body in several files",
    "same enum twice": "two enumerators of these names in another enum too",
    "same constant twice": "a constant of this name and value in several files; each file has its own versions",
    "same table twice": "an initializer of four or more elements that stands somewhere else too",
    "same function twice": "a body of twelve or more tokens that stands somewhere else too",
    "declared in a source": "a function or variable of another file, declared outside of its header",
    "goto": "a jump to a label",
    "bare block": "braces that belong to no statement",
    scan.DEVICE: "a form that costs units of its budget and that nobody writes for its own sake",
    scan.REPEATED: "a call that writes out what the parameter has as its default; `homm4 defaults --fix` leaves it out",
    "assignment in a condition": "`if (x = f())`",
    "comma operator": "outside of the head of a for",
    "condition as statement": "c ? f() : g();",
    "compiler expansion": "written out although the compiler writes it",
    "evidence": "an Evidence paragraph longer than six lines",
    "address in a comment": "outside of an Evidence paragraph",
    "score in a comment": "a percentage, or what makes a function exact",
    scan.WARNING: "a value that may be missing, a name that hides another, a case that falls through, and more of this sort",
    "said to be unused": "a comment that calls something unused, without the heading Dead in retail",
    "dead code": "a function without a claim and without that heading whose name stands nowhere else, or a heading in other words",
}
if not image.IS_GAME:
    del KINDS["proven name"], KINDS["call 2002 lacks"]
#: The detail of an unread local whose heading has no witness.
UNPROVEN = "only set, with a heading that nothing proves"
#: Kind -> what finds its places. The packages behind this one fill it: homm4.sema.debt, which is the command.
LATER: dict[str, Callable[[list[str]], list[tuple[str, str, int, str]]]] = {}
#: Kind -> whether its question was not asked of a file. Filled from there, too.
UNASKED: dict[str, Callable[[str], bool]] = {}
#: What `homm4 build --fast` shows at once: kind -> details, or all of them. These forms cost units of the inliner's budget.
WATCHED = {scan.DEVICE: (), "bare block": (), "true or false as number": ("compared",)}
ADDRESS = re.compile(r"\b0x00[0-9a-f]{6}\b|\b0x[4-9a][0-9a-f]{5}\b", re.I)
SCORE = re.compile(r"\b\d+(\.\d+)?%|\b(stays?|makes?|keeps?|is|are|becomes?) (not )?exact\b|\bbyte[- ]exact\b", re.I)
UNUSED = re.compile(r"\b(not|never|un)[ -]?(used|read)\b", re.I)
CHOICE = re.compile(r"\bchosen(?: for the match)?,?(?: and)? not proven\b", re.I)
#: A reason that calls the debug build as its witness.
CITES = re.compile(r"\bdebug (build|map)\b|\b2002\b", re.I)
#: The words of Heroes III, so that a search finds all of a kind.
DEAD = re.compile(r"Dead in retail \((never (read|called|reached|used)|redundant|debug build only)\)")


def comments(name: str, text: str, sites: dict[str, list]) -> None:
    """Whole-line comments by paragraph; a paragraph ends at an empty comment line or at code."""
    lines, at = text.split("\n"), 0
    while at < len(lines):
        start = at
        while at < len(lines) and re.match(r"\s*//\s*\S", lines[at]):
            at += 1
        block = [line.strip() for line in lines[start:at]]
        if block:
            evidence = any(re.match(r"//\s*Evidence\b", line) for line in block[:1])
            if evidence and len(block) > 6:
                sites["evidence"].append((f"{len(block)} lines", name, start + 1, block[0]))
            for number, line in enumerate(block, start + 1):
                if ADDRESS.search(line) and not evidence:
                    sites["address in a comment"].append(("", name, number, line))
                if SCORE.search(line.replace("(accepted for 100%)", "")):
                    sites["score in a comment"].append(("in evidence" if evidence else "", name, number, line))
        at = max(at, start + 1)
    for number, line in enumerate(lines, 1):
        if (comment := line.partition("//")[2]) and UNUSED.search(comment) and not re.match(r"\s*(Retail bug|Evidence)\b", comment) \
                and "Dead in retail" not in comment:
            sites["said to be unused"].append(("", name, number, line.strip()))
        if CHOICE.search(comment):
            sites["chosen form"].append(("for the match" if levers.CHOSEN.search(line) else "among equals", name, number, line.strip()))
        if "Dead in retail" in comment and not DEAD.search(comment):
            sites["dead code"].append(("other words", name, number, line.strip()))


def unclaimed(sites: dict[str, list]) -> None:
    """Functions of a source that have no address and no heading, and that nobody names: the original had them, or we made them up.

        // Dead in retail (never called):      <- a heading or a claim ends the search upwards
        void t_x::f()                          <- the name stands here and in the declaration above it, nowhere else
        {
    """
    code = {path: re.sub(r"//[^\n]*", "", text) for path, text in scan.texts().items()}
    uses = Counter(word for text in code.values() for word in re.findall(r"\w+", text))
    headers = Counter(word for path, text in code.items() if path.suffix == ".h" for word in re.findall(r"\w+", text))
    virtual = {name for text in code.values() for name in re.findall(r"\bvirtual\b[^;{()]*?(\w+)\s*\(", text)}
    for path in scan.units().values():
        lines, shown = code[path].split("\n"), scan.texts()[path].split("\n")
        for at in (number for number, line in enumerate(lines) if line.startswith("{")):
            top = at
            while top and lines[top - 1].strip() and not re.match(r"\s*(VA|DATA_AT)\(|.*[;{}]$|#", lines[top - 1]):
                top -= 1
            head = re.match(r"(?!inline|static inline|template|namespace|struct|class|enum|union)[^(=]*?((\w+)::)?(\w+)\(",
                            " ".join(lines[top:at]))
            if head is None or re.match(r"\s*VA\(", lines[top - 1]) or head[3] in (head[2], "operator") or head[3] in virtual:
                continue
            first = top
            while first and shown[first - 1].lstrip().startswith("//"):
                first -= 1
            above = headers[head[3]] + len(re.findall(rf"\b{head[3]}\b", "\n".join(lines[:top])))
            if uses[head[3]] <= 1 + min(above, 1) and "Dead in retail" not in "\n".join(shown[first:at]):
                sites["dead code"].append(("no heading", str(path.relative_to(ROOT)), top + 1, shown[top].strip()))


def several(rows: list[tuple], what) -> list[list[tuple]]:
    """The groups of declarations that agree in `what` and stand in more than one place."""
    groups = defaultdict(dict)
    for row in rows:
        if (same := what(row)) is not None:
            groups[same][row[2], row[3]] = row
    return [list(group.values()) for group in groups.values() if len(group) > 1]


def claimed(file: str, line: int) -> bool:
    """The declaration has an address of its own in the game: a claim stands right above it."""
    return line > 1 and re.match(r"\s*(VA|DATA_AT)\(", scan.texts()[ROOT / file].split("\n")[line - 2]) is not None


@cache
def known() -> set[str]:
    """`class::function` for every function of the debug build, constructors as `class::class`, others as `unit::function`."""
    operators = {"?4": "=", "?5": ">>", "?6": "<<", "?8": "==", "?9": "!=", "?R": "()", "?Y": "+=", "?Z": "-="}
    found = set()
    for table in ("shapes.tsv", "functions.tsv"):
        for row in tsv.read(tables.SYMBOLS / table):
            if parts := re.match(r"\?(\?[0-9A-Z]|\w+@)(?:(?:\?\$)?(\w+)@)?", row["name"]):
                name, owner = parts[1], parts[2] or row["unit"]
                found.add(f"{owner}::" + (owner if name == "?0" else "~" + owner if name == "?1" else
                                          "operator" + operators[name] if name in operators else name.strip("@")))
    return found


def written(sites: dict[str, list]) -> None:
    """Leaves out the copy functions that the debug build has as ordinary functions of a source: the original wrote them out."""
    ordinary = set()
    for row in tsv.read(tables.SYMBOLS / "shapes.tsv"):
        if row["kind"] == "ordinary" and (parts := re.match(r"\?\?([04])(\w+)@@", row["name"])):
            ordinary.add((parts[1], parts[2]))

    def original(detail: str, text: str) -> bool:
        name = re.search(r"(\w+)::(?:\1|operator=)\(", text)
        return name is not None and ("4" if detail == "assignment operator" else "0", name[1]) in ordinary

    sites["compiler expansion"] = [site for site in sites["compiler expansion"] if not original(site[0], site[3])]


def words(values: str) -> set[str]:
    """What the names of an enum say without the part that all of them begin with: k_army_event_win_combat -> win_combat."""
    names = [name.split("_") for name, _ in json.loads(values)]
    first = len(os.path.commonprefix(names)) if len(names) > 1 else 0
    return {"_".join(name[first:]) for name in names} - {"", "none", "count"}


def twice(records: dict[str, list], sites: dict[str, list]) -> None:
    ours = known() if image.IS_GAME else set()
    types = {name for table in ("shapes.tsv", "variables.tsv") for row in tsv.read(tables.SYMBOLS / table)
             for name in re.findall(r"W4(\w+)@", row["name"])} if image.IS_GAME else set()

    def original(row: tuple) -> bool:
        """The game or the debug build has this copy, so the original wrote it twice as well."""
        owner, _, name = re.sub(r"<.*?>", "", row[0]).rpartition("::")
        return claimed(row[2], row[3]) or f"{owner.split('::')[-1].strip('-') or Path(row[2]).stem}::{name}" in ours

    def add(kind: str, detail: str, group: list[tuple]) -> None:
        files = ", ".join(sorted({f"{Path(file).name}:{line}" for _, _, file, line in group}))
        for name, _, file, line in sorted(group, key=lambda row: row[2:])[1:]:
            sites[kind].append((detail, file, line, f"{name}   {files}"))

    for group in several(records["class"], lambda row: row[0] if "-" not in row[0].split("::") else None):
        add("same class twice", "", group)
    for group in several(records["class"], lambda row: (row[0].split("::")[-1], row[1])):
        if any("-" in row[0].split("::") for row in group):
            add("same class twice", "unnamed namespace", group)
    enums = sorted({(file, line): (name, values, file, line) for name, values, file, line in records["enum"]}.values(),
                   key=lambda row: row[2:])
    for at, one in enumerate(enums):
        for other in enums[at + 1:]:
            if len({name for name, _ in json.loads(one[1])} & {name for name, _ in json.loads(other[1])}) > 1:
                add("same enum twice", "", [one, other])
                continue
            # Two names in the debug build are two types, whatever their values are called.
            a, b = words(one[1]), words(other[1])
            if len(a & b) >= max(3, 0.7 * min(len(a), len(b))) and not {row[0].split("::")[-1] for row in (one, other)} <= types:
                add("same enum twice", "same words", [one, other])
    for group in several(records["constant"], lambda row: (row[0].split("::")[-1], row[1]) if "version" not in row[0] else None):
        if all(claimed(*row[2:]) for row in group):
            continue
        add("same constant twice", "text" if '"' in group[0][1] else "value", group)
    for group in several(records["table"], lambda row: row[1]):
        if all(claimed(*row[2:]) for row in group):
            continue
        add("same table twice", "", group)
    for group in several(records["function"], lambda row: row[1] if row[1].count(" ") >= 14 else None):
        owners, names = zip(*(re.sub(r"<.*?>", "", row[0]).rpartition("::")[::2] for row in group))
        if len(set(zip(owners, names))) == 1 and (owners[0] not in ("", "-") or len({row[2] for row in group}) == 1):
            continue                                        # overloads, for const and not const above all
        if all(map(original, group)):
            continue
        free = all(owner in ("", "-") for owner in owners)
        add("same function twice", ("free" if free else "member") + (", same name" if len(set(names)) == 1 else ""), group)
    sites["declared in a source"] += [("variable" if "extern" in text and "(" not in text else "function", file, line, name)
                                      for name, text, file, line in records["declared in a source"]]


@cache
def symbols() -> set[str]:
    """The decorated names of the debug build and those that are certain of Complete, with one spelling for the unnamed namespace."""
    folder = ROOT / "config/symbols"                                    # the editor shares functions with the game
    return {nameless(row["name"]) for table in ("shapes.tsv", "functions.tsv") for row in tsv.read(folder / table) if row.get("tier") != "C"}


def nameless(name: str) -> str:
    return re.sub(r"\?(%[^@]*|A0x[0-9A-Fa-f]+)@", "?A@", name)


def ints(records: dict[str, list]) -> list[tuple]:
    """What scan.meets found, over all units: an int that always meets the same enum. What a decorated name proves to be an int stays.

        t_combat_path_data::direction    meets k_north, a t_direction ...      in one unit
                                         and get_direction(...) == ...         in another: one place, at the declaration
        int m_type; // a t_adventure_event_type                                the comment says it
    """
    enums = {name for name, *_ in records["enum"]}
    rows = [(detail, file, line, *json.loads(value)) for detail, value, file, line in records["meets"]]
    for detail, value, file, line in records["remark"]:
        name, type_, words, decorated = json.loads(value)
        for word in words:
            found = {enum for enum in enums if enum == word or enum.endswith(f"::{word}")}
            if len(found) > 1:                                      # a t_type of several classes: that of its own
                found = {enum for enum in found if name.startswith(enum.rpartition("::")[0] + "::")}
            rows += [(detail, file, line, name, type_, enum, decorated, "the comment") for enum in found]
    things = defaultdict(set)
    for detail, file, line, name, type_, enum, decorated, place in rows:
        if nameless(decorated) not in symbols():
            things[detail, file, line, name].add((enum, place, type_))
    found = []
    for (detail, file, line, name), uses in things.items():
        if len({enum for enum, *_ in uses}) == 1:
            enum, _, type_ = min(uses)
            places = sorted({place for _, place, _ in uses})
            more = f" and {len(places) - 4} more" if len(places) > 4 else ""
            found.append((detail, file, line, f"{type_} {name}: {enum} in {', '.join(places[:4])}{more}"))
    return found


def proven(sites: dict[str, list]) -> None:
    """Names of the debug build of October 2002 that the source lacks, without those that Complete changed for a reason that
    config/reviews gives already: debug_map.tsv, absent.tsv."""
    code = {path: re.sub(r"//[^\n]*", "", text) for path, text in scan.texts().items()}
    words = {word for text in code.values() for word in re.findall(r"\w+", text)}
    flat = re.sub(r"\s+", "", " ".join(code.values()))
    own = {row["unit"] for row in tsv.read(tables.SYMBOLS / "units.tsv")}
    # The tables name a unit after its object, and so its source. Some of our units have the name of a neighbor.
    source = {**scan.units(), **{path.stem: path for path in scan.units().values()}}

    def changed(unit: str, name: str, cause: str = "") -> bool:
        return any(change.covers(cause or change.cause, unit, name) for change in tables.changes())

    def add(detail: str, unit: str, text: str) -> None:
        if detail != "type" and changed(unit, text.lower() if detail == "assert" else text, {"assert": "string"}.get(detail, detail)):
            return
        if unit in own:
            path = source.get(unit)
            sites["proven name"].append((detail, str(path.relative_to(ROOT)) if path else f"({unit})", 0, text))

    types, open_ = {}, set()
    for row in tsv.read(tables.SYMBOLS / "variables.tsv"):
        if row["kind"] == "assert":
            if "assert(" + re.sub(r"\s+|\.\.\.$", "", row["name"]) not in flat:
                add("assert", row["unit"], row["name"])
        elif re.match(r"\?(\w+)@(?!\?\$)", row["name"]) and row["unit"] in source:
            # A variable is defined in its unit: the word elsewhere is another thing.
            name = row["name"][1:].partition("@")[0]
            if not re.search(rf"\b{name}\b", code[source[row["unit"]]]):
                add("variable", row["unit"], row["name"])
        elif (name := row["name"][1:].partition("@")[0]) not in words:
            add("variable", row["unit"], row["name"])
    for row in tsv.read(tables.SYMBOLS / "shapes.tsv") + tsv.read(tables.SYMBOLS / "variables.tsv"):
        if row["kind"] != "assert":
            for name in re.findall(r"(?:[UV]|W4)(t_\w+)@", row["name"]):
                types.setdefault(name, row["unit"])
                if name not in words and name not in open_ and not changed(row["unit"], row["name"]):
                    open_.add(name)
    for name, unit in types.items():
        # A unit without a function or a table lost all of them to the linker, and its types with them.
        if name in open_ and "{" in code.get(source.get(unit), ""):
            add("type", unit, name)


def devices(names: list[str]) -> list[str]:
    """What `homm4 build --fast` prints about these units: levers without a row or a flag, and one line for each unit that has a place of
    WATCHED which nobody has reviewed."""
    headers = {path: unit for unit, paths in scan.owners().items() for path in paths}
    rows, lines = tables.rows(REVIEWS), levers.unpaired(names)
    for name in names:
        if name not in scan.units():
            continue
        header = scan.FOLDERS[1] / f"{name}.h"
        read = {name, headers.get(header, name)}
        own = {str(path.relative_to(ROOT)) for path in (scan.units()[name], header)}
        found = [site for unit in sorted(read) for site in scan.read(unit)["sites"]
                 if site[2] in own and site[1] != scan.SAID and (site[1] in WATCHED.get(site[0], ()) or WATCHED.get(site[0]) == ())
                 and not levers.over(site[2], site[3]) and not any(stays(row, *site[:3], site[4]) for row in rows)]
        if found:
            groups = defaultdict(list)
            for kind, detail, file, line, _ in found:
                groups[detail or kind].append(str(line) if file.endswith(".cpp") else f"{Path(file).name}:{line}")
            lines.append(f"{name}: not reviewed, and it only moves the inliner (`{COMMAND}`): " + "; ".join(
                f"{what} {', '.join(places[:4])}" + (f" and {len(places) - 4} more" if len(places) > 4 else "")
                for what, places in groups.items()))
    return lines


def measure(names: list[str]) -> tuple[dict[str, list], list[str]]:
    sites, records, errors = scan.gather(names)
    if image.IS_GAME:
        written(sites)
        proven(sites)
    twice(records, sites)
    sites["enum kept as int"] = ints(records)
    if image.IS_GAME:
        inside = {(file, line): function for function, _, file, line in records["unread"]}
        sites[scan.DEVICE] = [(UNPROVEN if site[0] == scan.SAID and lacks(site[1], inside[site[1:3]]) else site[0], *site[1:])
                              for site in sites[scan.DEVICE]]
    for kind, find in LATER.items():
        sites[kind] += find(names)
    unclaimed(sites)
    for path in dict.fromkeys(path for name in names for path in scan.owners()[name]):
        comments(str(path.relative_to(ROOT)), scan.texts()[path], sites)
    sites["flagged"] = [("", flag.file, flag.line, flag.text) for flag in levers.flags()]
    # The whole line, so that a row can ask for what the comment says.
    lines = {ROOT / file: scan.texts()[ROOT / file].splitlines() for _, file, _, _ in sites["placeholder"]}
    sites["placeholder"] = [(detail, file, number, lines[ROOT / file][number - 1].strip())
                            for detail, file, number, _ in sites["placeholder"]]
    # A local that nobody reads is counted once, also when a comment says so.
    unread = {site[1:3] for site in sites[scan.DEVICE] if site[0] in ("only set", scan.SAID)}
    sites["said to be unused"] = [site for site in sites["said to be unused"] if site[1:3] not in unread]
    return {kind: sorted(set(sites[kind]), key=lambda site: site[1:3]) for kind in KINDS}, errors


def lacks(file: str, function: str = "") -> bool:
    """The debug build has no unit of this name, nor of that of the source beside the header, or it does not have the function. So it
    cannot be a witness here."""
    path = ROOT / file
    names = {unit for unit, source in scan.units().items() if source == path or path.suffix == ".h" and source.stem == path.stem}
    if names and not names & {unit for unit, *_ in tables.debug_units()}:
        return True
    owner, _, name = re.sub(r"<.*?>", "", function).rpartition("::")
    owner = owner.rpartition("::")[2].strip("-")
    if not name or name.startswith("operator"):                         # known() has only some operators
        return False
    return not any(has.endswith(f"::{name}") if not owner else has == f"{owner}::{name}" for has in known())


def unwitnessed(row: dict[str, str], file: str) -> bool:
    """The reason calls on the debug build, which lacks this unit, and names no other unit that it has."""
    return (image.IS_GAME and CITES.search(row["reason"]) is not None and lacks(file)
            and not {unit for unit, *_ in tables.debug_units()} & set(re.findall(r"\w+", row["reason"])))


def stays(row: dict[str, str], kind: str, detail: str, file: str, text: str) -> bool:
    return row["kind"] in (kind, f"{kind}:{detail}") and fnmatchcase(file, row["file"]) and fnmatchcase(text, row["text"])


def unasked(row: dict[str, str]) -> bool:
    """The scan could not ask the question that the row answers, because the file changed since its debug object was made."""
    question = UNASKED.get(row["kind"].partition(":")[0])
    return question is not None and question(row["file"])


def reviewed(sites: dict[str, list]) -> tuple[dict[str, list], dict[str, list], int]:
    """Take out what config/reviews/debt.tsv keeps and what a comment keeps, and count the rows that keep nothing and the levers without
    a flag or a row: the command then fails."""
    kept, spent = {kind: [] for kind in KINDS}, 0
    for row in tsv.read(REVIEWS) if REVIEWS.is_file() else []:
        kind = row["kind"].partition(":")[0]
        if kind not in KINDS:
            print(f"[debt] {REVIEWS.relative_to(ROOT)}: no kind {kind!r}: {row['file']} {row['text']}", file=sys.stderr)
            spent += 1
            continue
        left = [site for site in sites[kind] if not stays(row, kind, site[0], site[1], site[3])]
        if len(left) == len(sites[kind]) and not unasked(row):
            print(f"[debt] {REVIEWS.relative_to(ROOT)} has a spent row: {row['kind']} {row['file']} {row['text']}", file=sys.stderr)
            spent += 1
        if false := [site for site in sites[kind] if site not in left and unwitnessed(row, site[1])]:
            print(f"[debt] {REVIEWS.relative_to(ROOT)}: the debug build has no {Path(false[0][1]).stem}, so it cannot be the reason: "
                  f"{row['kind']} {row['file']} {row['text']}", file=sys.stderr)
            spent += 1
        kept[kind] += [(*site, row["reason"]) for site in sites[kind] if site not in left and site not in false]
        sites[kind] = [site for site in sites[kind] if site in left or site in false]
    excused = {kind: [] for kind in KINDS}
    for kind in WATCHED:
        left = []
        for site in sites[kind]:
            if comment := excuse(*site[:3]):
                excused[kind].append((*site, comment))
            else:
                left.append(site)
        sites[kind] = left
    for line in (wrong := levers.unpaired()):
        print(f"[debt] {line}", file=sys.stderr)
    return kept, excused, spent + len(wrong)


def excuse(detail: str, file: str, line: int) -> str:
    """The comment that keeps this place without a row, with its line, or ""."""
    if detail == scan.SAID:
        lines = scan.texts()[ROOT / file].split("\n")
        at = next(number for number in range(line, 0, -1) if "Dead in retail" in lines[number - 1])
        return f"{at}: {lines[at - 1][lines[at - 1].index('//'):]}"
    flag = levers.over(file, line)
    return f"{flag.line}: {flag.text}" if flag else ""


def page(sites: dict[str, list], kept: dict[str, list], excused: dict[str, list]) -> str:
    lines = [f"<!-- Written by `{COMMAND} --write-readme`; do not edit. -->"]
    if image.IS_GAME:
        lines += ["# Reconstruction debt", "",
                  "What a reconstruction leaves in the source and its authors would probably not have written, over `src/game` and",
                  "`include/game`. A count is a list to read, not a number of errors: a cast can be right, and a constant can stand in two",
                  "files because the original had it so. `homm4 debt --sites KIND` lists the places. What was read and stays has a row with",
                  "the reason in [config/reviews/debt.tsv](../../config/reviews/debt.tsv) and counts as kept. A comment keeps a place where it",
                  "says `Dead in retail` of a local, or above the function that one of its forms is chosen or flagged: `homm4 debt --kept KIND`",
                  "shows these too. The [source cleanup](../cleanup/README.md) says how a place is closed."]
    else:
        lines += ["# Editor reconstruction debt", "",
                  f"Use `{COMMAND} --sites KIND` to review the editor's own files. The [editor review](../cleanup/editor.md)",
                  f"tracks the work. Exceptions belong in `{REVIEWS.relative_to(ROOT)}`. The two game debug checks do not apply."]
    lines += ["", "|  | Kind | Open | Kept by a row | By a comment | What it is |", "| --- | --- | ---: | ---: | ---: | --- |"]
    lines += [f"| [{' ' if found else 'x'}] | {kind} | {len(found):,} | {len(kept[kind]):,} | {len(excused[kind]):,} | "
              f"{KINDS[kind].replace('|', chr(92) + '|')} |" for kind, found in sites.items()]
    return "\n".join(lines) + "\n"


def digest(file: str) -> str:
    return hashlib.sha256((ROOT / file).read_bytes()).hexdigest()


def unread() -> int:
    """Files that nobody has read whole, or that changed since."""
    files = {str(path.relative_to(ROOT)) for path in scan.texts()}
    rows = tables.rows(READ)
    names = Counter(row["file"] for row in rows)
    if wrong := sorted(file for file, count in names.items() if file not in files or count > 1):
        raise SystemExit(f"[debt] {READ.relative_to(ROOT)}: no such file, or two rows: {', '.join(wrong)}")
    read = {row["file"] for row in rows if row["sha256"] == digest(row["file"])}
    for file in sorted(files - read):
        print(f"{file}  {'changed since' if file in names else 'never'}")
    print("[debt] read whole: " + ", ".join(f"{sum(file.endswith(kind) for file in read)} of {sum(file.endswith(kind) for file in files)} {what}"
                                            for kind, what in ((".cpp", "sources"), (".h", "headers"))))
    return 0


def read(files: list[str]) -> int:
    """Put the hash of each file as it is now into its row. Who reads a file for the first time writes the row."""
    lines, left = READ.read_text().split("\n"), dict.fromkeys(files)
    for at, line in enumerate(lines):
        if (fields := line.split("\t"))[0] in left:
            lines[at] = "\t".join([*fields[:4], digest(fields[0])])
            del left[fields[0]]
    if left:
        raise SystemExit(f"[debt] {READ.relative_to(ROOT)} has no row for {', '.join(left)}")
    tsv.write_if_changed(READ, "\n".join(lines).encode())
    print(f"[debt] {READ.relative_to(ROOT)}: {len(set(files))} files are read as they are now")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog=COMMAND, description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--sites", action="append", metavar="KIND[:DETAIL]")
    parser.add_argument("--kept", action="append", metavar="KIND[:DETAIL]")
    parser.add_argument("--stale", action="store_true")
    parser.add_argument("--files", action="store_true")
    parser.add_argument("--unread", action="store_true")
    parser.add_argument("--read", nargs="+", metavar="FILE")
    parser.add_argument("--errors", action="store_true", help="what clang could not read")
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--save", type=Path)
    parser.add_argument("--against", type=Path)
    parser.add_argument("--write-readme", action="store_true", help=f"write {PAGE.relative_to(ROOT)}")
    args = parser.parse_args(argv)
    if strangers := set(args.unit) - set(scan.units()):
        raise SystemExit(f"[debt] no source of the {image.KEY}: {', '.join(sorted(strangers))}")
    if args.unread:
        return unread()
    if args.read:
        return read(args.read)
    # What stands in two files shows only when both are read, so every unit is; the named ones choose the files.
    sites, errors = measure(list(scan.units()))
    if refused := sorted({error.partition(":")[0] for error in errors}):
        print(f"[debt] clang refuses something in {', '.join(refused)} (--errors), and warns of nothing behind it", file=sys.stderr)
    kept, excused, spent = reviewed(sites)
    if args.write_readme:
        if args.unit:
            parser.error("--write-readme counts all units")
        PAGE.parent.mkdir(parents=True, exist_ok=True)
        tsv.write_if_changed(PAGE, page(sites, kept, excused).encode())
        print(f"[debt] {PAGE.relative_to(ROOT)}: {sum(map(len, sites.values()))} places open, {sum(map(len, kept.values()))} kept by a "
              f"row, {sum(map(len, excused.values()))} by a comment")
        return spent > 0
    if args.stale:
        return spent > 0                # reviewed has named them
    if args.unit:
        files = {str(path.relative_to(ROOT)) for name in args.unit for path in (scan.units()[name], scan.FOLDERS[1] / f"{name}.h")}
        sites, kept, excused = ({kind: [site for site in found if site[1] in files] for kind, found in places.items()}
                                for places in (sites, kept, excused))
    if args.errors:
        print("\n".join(errors))
        return 0
    for sources, wanted in [((sites,), name) for name in args.sites or ()] + [((kept, excused), name) for name in args.kept or ()]:
        kind, _, detail = wanted.partition(":")
        if kind not in KINDS:
            raise SystemExit(f"[debt] no kind {kind!r}; the table has {', '.join(KINDS)}")
        for source in sources:
            for what, file, line, text, *reason in source[kind]:
                if not detail or what == detail:
                    print(f"{file}:{line}  {what + '  ' if what else ''}{text}"
                          + "".join(f"\n    {'comment in line ' if source is excused else ''}{why}" for why in reason))
    if args.files:
        for file, count in Counter(site[1] for found in sites.values() for site in found).most_common(60):
            print(f"  {count:>5}  {file}")
    if args.sites or args.kept or args.files:
        return spent > 0
    counts = {kind: len(found) for kind, found in sites.items()}
    if args.json:
        print(json.dumps([{"key": kind, "open": len(found), "kept": len(kept[kind]),
                           "by comment": len(excused[kind])} for kind, found in sites.items()], indent=1))
        return spent > 0
    before = json.loads(args.against.read_text()) if args.against else {}
    print(f"  {'Kind':<28}{'Places':>7}{'Files':>7}" + (f"{'Before':>8}" if before else "") + f"{'Kept':>6}{'Comment':>9}   Details")
    for kind, found in sites.items():
        details = Counter(site[0] for site in found if site[0]).most_common(6)
        print(f"  {kind:<28}{len(found):>7}{len({site[1] for site in found}):>7}"
              + (f"{before.get(kind, 0):>8}" if before else "") + f"{len(kept[kind]):>6}{len(excused[kind]):>9}   "
              + ", ".join(f"{detail} {count}" for detail, count in details))
    print(f"  {'all':<28}{sum(counts.values()):>7}" + " " * 7 + (f"{sum(before.values()):>8}" if before else ""))
    if args.save:
        args.save.write_text(json.dumps(counts, indent=1) + "\n")
    return spent > 0


if __name__ == "__main__":
    raise SystemExit(main())
