"""homm4.sema.inlines - every inline function and macro, and the places where one of them may be written out by hand.

  homm4 sema inlines TARGET...       a unit (its source and the header of the same name), a file or a function (`class::name`, or one
                                     of several with the name: 'class::name(int) const'). The first line of a function says how it
                                     compares with 2002 and what somebody noted who has read it
      --todo                         only what is left to read: first the functions that 2002 has otherwise, then those that it does not
                                     have; those equal to 2002 are only counted, unless a macro could hide in one
      --least N                      rows of less weight are left out (3); a member, a call or a rare number counts 2, an operator 1
      --equal                        the similar rows of every function, also where 2002 speaks against them
      --row                          the targets are rows: what they are, their forms, who calls them
      --read [--note TEXT]           writes to the ledger that these functions have been read. A function that somebody has read and that
                                     is still the same keeps its note, unless the target is the function itself; one that has changed
                                     since is entered anew, with the old note behind "before:". Of several functions with one name each
                                     is named by its signature
      --read --again                 these too, with the new note; the old one stays behind it: "...; before: ..."
      --read --replace --note TEXT   for functions by name: the new note only, when the old one is settled or was wrong
  homm4 inlines --progress           how many functions 2002 settles, how many differ from it or are Complete's alone, how many of them
                                     are still to be read; the table is build/inlines-state.tsv. It also counts the distances that
                                     `sema inlines` proposes by, so run it after a merge
  homm4 inlines --refresh            the database again, after a helper has changed or come in
  homm4 inlines --write              config/inlines/game.tsv from the source, the objects of the debug build and its map. "2002" is the
                                     answer of a debug object, so every unit must have one made from the source as it is; else it
                                     names those that lack one and writes nothing. A note stays with its function when the signature
                                     changes, and one whose function is gone is printed
  homm4 inlines --places             the similar places of the whole game, counted and listed; with --least
  homm4 inlines --repeats            the other direction: runs of statements that come three times or more and have no helper, with how
                                     many of the places have the length and the calls of 2002 (there they were written out)
  None of these compiles more than the units that a target means; the other debug objects are those of the main branch.

    src/ include/ --trees--> build/shared/trees/ --\
    config/inlines/*.tsv --------------------------+--> build/inlines.bin (rows, forms, uses) --> text
    the debug objects, symbols/shapes.tsv --calls.py--> the places of each function --/
    config/inlines/lost.tsv         what became of the inline functions that 2002 has first in a unit and ours lacked
    config/inlines/read/FILE.tsv    the ledger, one table for each source and header; a function that changed counts as not read

2002 is the strong witness, since nothing was copied into its caller there; that code looks like a helper is a weak one (nine of nine such
places were wrong in ten units, five of nine in others). So:

    equal to 2002      the size and every call: no inline function is lost in it, whatever it looks like. Only a macro leaves no call.
    differs from 2002  each place, `*`, with the distances from call to call there and here. Has 2002 one call more, the functions that
                       fit its distance follow (calls.py says how); a known sign is said behind the place: an assert, `iter++`, `= 0`.
                       "one call": 2002 has a single one where ours has all calls of the function named, in its order. That is right in
                       every second place.
    not in 2002        only here the similar rows are proposed, and the statements that stand in other functions, too ("repeated").

Write the call and ask `homm4 sema shape FUNCTION` whether the sizes come nearer; then the budget of the inliner decides (does the function
stay as it is with the call?). Differences may have another reason: Complete changed the code, or a called function got a parameter, like
`ok_dialog`, which moves every place that calls it.

The map of 2002 holds every inline function that the game used then: it has `std::_cpp_min` and `std::_cpp_max`, and neither a clamp nor a
lerp nor a rotation. So a helper that it does not have is a macro, or came with Complete. Values are held between two bounds in three
different ways by functions that are exact, so that was no macro either.
"""
from __future__ import annotations

import argparse
import hashlib
import marshal
import re
import time
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass
from functools import cache
from pathlib import Path

from homm4.build import debug_link
from homm4.cleanliness import patterns, scan, trees
from homm4.compare import report
from homm4.compile import claims
from homm4.core import cpp_tokens, tables, tsv
from homm4.core.project import ROOT
from homm4.sema import brief, calls, listing, shape
from homm4.sema.calls import ALONE, DIFFERS, SETTLED, STATES, UNKNOWN, Debug, beside
from homm4.sema.function import Function, Index, die

NAMED = 12              # units in a message
TABLES = ROOT / "config/inlines"
GAME = TABLES / "game.tsv"
LEDGER = TABLES / "read"
DATABASE = ROOT / "build/inlines.bin"
HEADER = ["name", "kind", "origin", "home", "evidence", "signature", "body", "cost", "first", "uses", "note"]
READ = ["name", "hash", "note"]
#: What became of the inline functions that 2002 has first in a unit and ours lacked, `calls.Names.lost`, as far as somebody has looked.
LOST = TABLES / "lost.tsv"
SETTLED_LOST = ("put back", "there already", "replaced")
#: Written by --progress: every function of the game with its state.
STATE = ROOT / "build/inlines-state.tsv"
LEAST = 3.0
#: The note of a row for a helper that only 2002 has.
ABSENT = "not in our source"
BANNER = "Written by `homm4 inlines --write`: what a compiler may put into its caller, from our source and the map of 2002."


@dataclass
class Row:
    name: str
    kind: str
    origin: str
    home: str
    evidence: str
    signature: str
    body: str
    cost: str
    first: str
    uses: str
    note: str
    tree: list | None = None

    def fields(self) -> list[str]:
        return [getattr(self, name) for name in HEADER]

    def title(self) -> str:
        cost = f"cost {self.cost}, " if self.cost != "-" else ""
        return f"{self.name}  [{self.origin + ' ' if self.origin != 'game' else ''}{self.kind}, {self.evidence}, {cost}{self.uses} uses, {self.home}]"

    def gives_place(self) -> bool:
        """It returns a reference through which one can write."""
        result = self.signature.partition("(")[0]
        return "&" in result and "const" not in result

    def constructs(self) -> bool:
        return patterns.last(self.name) == patterns.last(self.name.rpartition("::")[0])

    def near(self, unit: str) -> str:
        """Whether the unit's source sees it."""
        return "" if self.origin != "game" or self.home.partition(":")[0] in reach(unit) else "  (its header is not included)"


# the rows -------------------------------------------------------------------------------------------------------------------------

def text_of(function: dict) -> str:
    """What stands between the braces, on one line, without comments and asserts."""
    lines = scan.texts()[ROOT / function["file"]].split("\n")[function["body"][2] - 1:function["end"]]
    items = [one for one in cpp_tokens.tokens("\n".join(lines)) if one.kind != "comment"]
    words, at = [], 0
    while at < len(items):
        if items[at].text == "assert":
            depth, at = 0, at + 1
            while at < len(items) and items[at].text != ";" or depth:
                depth += (items[at].text == "(") - (items[at].text == ")")
                at += 1
        else:
            words.append(" " if items[at].kind == "space" else items[at].text)
        at += 1
    text = "".join(words)
    return re.sub(r"\s+", " ", text[text.find("{") + 1:text.rfind("}")]).strip() or "-"


def is_row(function: dict) -> bool:
    """What a compiler may put into its caller: inline, static, or an ordinary one that is short."""
    return function["special"] != "destructor" and (function["inline"] or function["kind"] in ("static", "template")
                                                    or patterns.weight(function["body"]) <= 24)


def parameters(signature: str) -> str:
    """The types of the parameters without names and defaults: a function keeps them when it moves out of its class."""
    text = re.sub(r"operator\s*\(\s*\)", "operator", re.sub(r"^\s*template\s*<.*?>\s*(?=\w)", "", signature))
    parts, depth, end = [""], 0, len(text)
    for at in range(text.find("(") + 1, len(text)):
        if text[at] == ")" and not depth:
            end = at
            break
        depth += (text[at] in "(<[") - (text[at] in ")>]")
        if text[at] == "," and not depth:
            parts.append("")
        else:
            parts[-1] += text[at]
    types = [re.sub(r"(?<=[\s&*>])\w+$", "", part.partition("=")[0].strip()).replace(" ", "") for part in parts]
    return f"({','.join(types)}){'const' * bool(re.match(r'[)]\s*const', text[end:]))}"


#: What a row of the table and a function of the source have in common, the surest first.
SAME = (lambda name, signature, home: (name, signature, home.partition(":")[0]), lambda name, signature, home: (name, signature),
        lambda name, signature, home: (name, parameters(signature)), lambda name, signature, home: (name, parameters(signature).count(",")),
        lambda name, signature, home: name)


def take_over(rows: list[Row], known: list[dict[str, str]]) -> list[dict[str, str]]:
    """Give each function what the table says of it: evidence, first unit, note, and the cost, unless signature and body are others now.
    Several of one name and signature are told apart only if the table says the same of them. Returns the notes whose function is gone."""
    known = [row for row in known if row["body"] != "-" or row["uses"] != "-" or not row["note"].startswith(ABSENT)]
    for step, same in enumerate(SAME):
        former, fresh = defaultdict(list), defaultdict(list)
        for row in known:
            former[same(row["name"], row["signature"], row["home"])].append(row)
        for row in rows:
            fresh[same(row.name, row.signature, row.home)].append(row)
        placed = []
        for key, found in fresh.items():
            old = former.get(key, [])
            if not old or len({row["note"] for row in old}) > 1:
                continue
            for row in found:
                row.evidence, row.first, row.note = old[0]["evidence"], old[0]["first"], old[0]["note"]
                if step < 2 or len(old) == 1 and text_of(row.text) == old[0]["body"]:
                    row.cost = old[0]["cost"]
            placed += [*map(id, found), *map(id, old)]
        placed = set(placed)
        known, rows = [row for row in known if id(row) not in placed], [row for row in rows if id(row) not in placed]
    return [row for row in known if row["note"] != "-"]


def game_rows(units: dict[str, list[dict]]) -> list[Row]:
    calls = Counter()
    for found in units.values():
        for function in found:
            count_calls(function["body"], calls)
    rows = []
    for found in units.values():
        for one in found:
            if not is_row(one):
                continue
            home = f"{one['file'].removeprefix('include/game/')}:{one['line']}"
            kind = "inline" if one["kind"] == "free" and one["inline"] else "ordinary" if one["kind"] == "free" or \
                one["kind"] == "member" and not one["inline"] else one["kind"]
            rows.append(Row(one["name"], kind, "game", home, "ours", one["signature"], "", "-", "-", str(calls[one["name"]]), "-", one["body"]))
            rows[-1].text = one
    return rows


def count_calls(node: list, calls: Counter) -> None:
    if node[0] in ("call", "ctor", "fn"):
        calls[f"{node[1]}::{patterns.last(node[1])}" if node[0] == "ctor" else node[1].partition("{")[0]] += 1
    for child in node[3:]:
        count_calls(child, calls)


def collected_rows() -> list[Row]:
    """The rows of the other tables, their bodies read by clang."""
    rows = [Row(*(row[name] for name in HEADER)) for path in sorted(TABLES.glob("*.tsv")) if path not in (GAME, LOST) for row in tsv.read(path)]
    lines = ["#include \"precompiled.h\""]                       # a struct for each: a row that clang cannot read spoils only itself
    for at, row in enumerate(rows):
        if row.body != "-":
            lines.append(f"#line {at + 1} \"row\"")
            head = re.sub(r"((?:\w+::)*operator\s*[^\s(]+|[\w:~]+)\s*(?=\()", f"row_{at} ", row.signature, count=1)
            lines.append(f"template<class T, class U, class V> struct t_row_{at} {{ static {head} {{ {row.body} }} }};")
    source = ROOT / "build/rows.cpp"
    found = trees.Trees(source, {str(source): "row"}, "\n".join(lines) + "\n").found
    for one in found:
        if match := re.search(r"row_(\d+)$", one["name"]):
            rows[int(match[1])].tree = one["body"]
    if unread := [row.name for row in rows if row.body != "-" and not row.tree]:
        print(f"[{len(unread)} rows of the other tables have a body that clang does not read: {' '.join(unread[:12])}]")
    return rows


@cache
def stamp() -> str:
    return time.strftime("%d %B %H:%M")


def refresh() -> dict:
    units = trees.every(list(scan.units()))
    rows = game_rows(units)
    take_over(rows, tsv.read(GAME) if GAME.is_file() else [])
    rows += collected_rows()
    users = defaultdict(set)
    for found in units.values():
        for function in found:
            calls = Counter()
            count_calls(function["body"], calls)
            for name in calls:
                users[name].add(function["name"])
    data = {"made": stamp(), "rows": [[*row.fields(), row.tree] for row in rows],
            "users": {name: sorted(found) for name, found in users.items()}}
    DATABASE.write_bytes(marshal.dumps(data))
    return data


@cache
def database() -> dict:
    data = marshal.loads(DATABASE.read_bytes()) if DATABASE.is_file() else refresh()
    data["rows"] = [Row(*row) for row in data["rows"]]
    return data


@cache
def reach(unit: str) -> frozenset[str]:
    """The homes of the rows that this source can use: its headers and itself."""
    path = scan.units()[unit]
    return frozenset([str(path.relative_to(ROOT)), *(header.name for header in scan.closure(path))])


@cache
def every_pattern(unit: str, least: float) -> patterns.Patterns:
    """The forms of every row that a call in this unit could put into its caller: a row of another source stands behind a call."""
    source = str(scan.units()[unit].relative_to(ROOT))
    rows = [row for row in database()["rows"] if row.tree and (not row.home.startswith("src/") or row.home.startswith(source + ":"))]
    # `if (x < 1) x = 1;` is not `x = max(x, 1);`, which stores in any case: 700 places of min and max that are none.
    forms = [form for row in rows for form in patterns.forms(row, row.tree, row.gives_place(), row.constructs())
             if row.origin == "game" or form.form != "assigned"]
    return patterns.Patterns(forms, least)


@cache
def macro_names() -> re.Pattern:
    return re.compile(rf"\b(?:{'|'.join(sorted({re.escape(row.name) for row in database()['rows'] if row.kind == 'macro'}))})\b")


# a function against them ----------------------------------------------------------------------------------------------------------

def mark(function: dict) -> str:
    return hashlib.sha256(repr(patterns.strip_lines(function["body"])).encode()).hexdigest()[:12]


@dataclass
class Hit:
    line: int
    end: int
    weight: float
    form: str
    owners: list[Row]
    inside: list[str]               # rows of less weight that lie in it


def hits(unit: str, function: dict, least: float) -> list[Hit]:
    """The rows that could stand in it, without those that it is itself, one for each place and form."""
    found = {}
    whole = patterns.strip_lines(function["body"])
    text = scan.texts()[ROOT / function["file"]].splitlines()
    for place in every_pattern(unit, least).places(function["body"]):
        here = "\n".join(text[place.line - 1:place.end])                              # clang shows a macro of the source written out
        owners = [row for row in place.pattern.owner
                  if row.name != function["name"] and not (row.kind == "macro" and macro_names().search(here))]
        if len(owners) < len(place.pattern.owner) and len(function["body"]) - 3 <= len(place.pattern.trees):
            continue                                                                # it is that helper, under another class
        if any(patterns.strip_lines(row.tree) == whole for row in owners):          # two helpers with one body
            continue
        if owners:
            key = place.line, place.end, tuple(row.name for row in owners)
            if key not in found or found[key].weight < place.pattern.weight:
                found[key] = Hit(place.line, place.end, place.pattern.weight, place.pattern.form, owners, [])
    kept = []
    for hit in sorted(found.values(), key=lambda hit: (-hit.weight, hit.line)):
        around = next((one for one in kept if one.line <= hit.line and hit.end <= one.end), None)
        if around is None:
            kept.append(hit)
        elif hit.owners[0].name not in around.inside:
            around.inside.append(hit.owners[0].name)
    return sorted(kept, key=lambda hit: hit.line)


def reads(function: dict) -> list[tuple[int, str, str]]:
    """(line, member, getter): members read from outside of their class although it has a function for it."""
    getters, found = all_getters(), []

    def look(node: list, stored: bool) -> None:
        if node[0] == "." and not stored and node[1] in getters and not (node[3][0] == "*" and node[3][3][0] == "this"):
            if patterns_class(node[1]) != function["class"]:
                found.append((node[2], node[1], getters[node[1]]))
        for at, child in enumerate(node[3:]):
            look(child, at == 0 and node[0].endswith("=") and node[0] not in ("==", "!=", "<=") or node[0] in ("&", "++", "--"))

    look(function["body"], False)
    return found


def patterns_class(name: str) -> str:
    return name.rpartition("::")[0]


@cache
def all_getters() -> dict[str, str]:
    found = {}
    for row in database()["rows"]:
        if row.tree and len(row.tree) == 4 and row.tree[3][0] == "return" and len(row.tree[3]) == 4:
            value = row.tree[3][3]
            if value[0] == "." and value[3][0] == "*" and value[3][3][0] == "this":
                found.setdefault(value[1], row.name)
    return found


# the ledger -----------------------------------------------------------------------------------------------------------------------

def ledger(file: str) -> dict[str, dict[str, str]]:
    path = LEDGER / f"{file}.tsv"
    return {row["name"]: row for row in tsv.read(path)} if path.is_file() else {}


@cache
def owner() -> dict[str, str]:
    """File -> the unit it is read with."""
    return {path.name: unit for unit, files in scan.owners().items() for path in files}


def functions_of(file: str) -> list[dict]:
    return [one for one in trees.read(owner()[file]) if one["file"].endswith("/" + file)]


def files_of(target: str) -> list[str]:
    """The files that a target means, a unit's source and the header of the same name; none if it is a function."""
    name = target.rpartition("/")[2]
    return [file for file in ([name] if "." in name else [f"{name}.cpp", f"{name}.h"]) if file in owner()]


def chosen(targets: list[str]) -> list[tuple[str, list[dict]]]:
    """(file, functions) that the targets mean."""
    found = []
    for target in targets:
        if files := files_of(target):
            found += [(file, functions_of(file)) for file in files]
            continue
        if not (own := functions_named(target)):
            die(f"{target}: no unit, file or function with a body has this name")
        found += own
    return found


def functions_named(target: str) -> list[tuple[str, list[dict]]]:
    """(file, functions) of a function by its address, by its name, or by its title: `class::name(int) const` is one of several with
    the name."""
    if target.lower().startswith("0x"):
        rva = Index().rva(target)
        for row in tsv.read(claims.CLAIMS / f"{tables.unit_of(rva)}.tsv"):
            if row["rva"] == f"{rva:#x}" and row["file"] != "-":
                file = Path(row["file"]).name
                return [(file, own)] if (own := [one for one in functions_of(file) if one["line"] == int(row["line"])]) else []
        return []
    name = without_arguments(target)
    class_, _, member = name.rpartition("::")
    wanted, titled = "".join(target.split()), "".join(target.split()) != "".join(name.split())

    def meant(one: dict) -> bool:
        own = "".join(one["title"].split()) if titled else one["name"]
        return own == wanted or own.endswith("::" + wanted)

    # Where it is written: behind its class, or in the class. A constructor's name alone stands in nearly every file.
    word = rf"(?<!\w){re.escape(member)}(?!\w)"
    there = [rf"\b{re.escape(patterns.last(class_))}\s*(?:<[^<>]*>\s*)?::\s*{word}\s*\(|\b(?:class|struct)\s+{re.escape(patterns.last(class_))}\b[^;(){{}}]*\{{"] \
        if class_ else []
    for text_of_it in map(re.compile, [*there, word]):
        files = sorted(path.name for path, text in scan.texts().items() if path.name in owner() and text_of_it.search(text))
        if found := [(file, own) for file in files if (own := [one for one in functions_of(file) if meant(one)])]:
            return found
    return []


def make(units: list[str]) -> None:
    """Make the debug objects. One that cannot be made is named, and the others are made all the same."""
    while units:
        try:
            return shape.make(units)
        except SystemExit as error:
            failed = set(re.findall(r"build/debug/(\w+)\.obj", "\n".join(re.findall(r"^FAILED: .*", str(error), re.M))))
            if not failed & set(units):
                raise
            reason = next((line for line in str(error).splitlines() if re.search(r"\berror\b", line)), "the compiler gives no reason")
            print(f"[{' '.join(sorted(failed))}: no debug object can be made from the source as it is, what follows compares the last one: "
                  f"{reason.strip()}]")
            units = [unit for unit in units if unit not in failed]


def comparisons(wanted: list[tuple[str, list[dict]]]) -> dict[tuple[str, int], Debug]:
    """What 2002 has of these functions. An inline function has its copy in the units that use it: the one that the last count has found
    is asked, and the first one of 2002. A unit is compiled only if its source or header has changed since its debug object was made."""
    known = scan.units()
    first = {row.home: row.first for row in database()["rows"] if row.first in known}
    counted, units = counted_in(), {}
    for file, functions in wanted:
        units.setdefault(owner()[file])
        for one in functions:
            if file.endswith(".h"):
                units |= dict.fromkeys(unit for unit in (first.get(f"{file}:{one['line']}"), counted.get((file, one["title"]))) if unit)
    files = {one["file"] for _, functions in wanted for one in functions}
    old = [unit for unit in units if (nearest := debug_link.nearest(unit)) is None or files & nearest[1]]
    make(old)
    found = {}
    for unit in units:
        for place, debug in beside(unit, files).items():
            if place not in found or STATES.index(debug.state) < STATES.index(found[place].state):
                found[place] = debug
    return found


@cache
def lacking(unit: str) -> dict[tuple[str, int], list[str]]:
    """(file, line) of a function that is not equal -> what the game's code has more often than ours, and the rows that would bring it."""
    path = report.REPORT / f"{unit}.json"
    if not path.is_file():
        return {}
    scores, found, index = report.functions(unit), {}, None
    for claim in tsv.read(claims.CLAIMS / f"{unit}.tsv"):
        score = scores.get(claim["name"], 100.0)
        if claim["rva"] == "-" or claim["file"] == "-" or score == 100.0:
            continue
        index = index or Index()
        one = Function(index, hex(int(claim["rva"], 16) + index.image.base), refresh=False)
        more = features(one.target) - features(one.base)
        found[claim["file"], int(claim["line"])] = [f"{score:.2f} at the last build here; " + ("the game's code has more:" if more else "same calls, offsets and numbers: what differs is order, registers or a name")]
        spelled = brief.undecorated([name for name in more if name[0] in "?@_"])
        for name, count in more.items():
            called = without_arguments(re.sub(r"\b(class|struct|enum) ", "", brief.short(spelled[name]))) if name in spelled else name
            rows = sorted({row.name for row in database()["rows"] if row.tree and called in calls_of(row)}) if name in spelled else []
            rows = rows if len(rows) <= 12 else []                                  # operator-> says nothing
            found[claim["file"], int(claim["line"])].append(
                f"  {count} x {called}" + (f"   which {', '.join(rows)} would bring" if rows else ""))
    return found


def features(text: str) -> Counter:
    """The calls, the offsets of members and the numbers of a disassembly. Offsets from the frame and small numbers say nothing."""
    found = Counter()
    for _, _, body, relocations in listing.reloc_rows(text):
        name, _, operands = body.partition(" ")
        if relocations:
            found.update(symbol for _, _, symbol in relocations if name.startswith("call"))
            continue
        for register, offset in re.findall(r"\[(e\w\w)(?: \+ \w+(?:\*\d)?)? \+ (0x[0-9a-f]+|\d+)\]", operands):
            if register not in ("ebp", "esp"):
                found[f"offset {int(offset, 0):#x}"] += 1
        if name in ("cmp", "push", "mov", "add", "sub", "and", "or", "imul", "test") and (match := re.search(r", (-?(?:0x[0-9a-f]+|\d+))$", operands)):
            if abs(value := int(match[1], 0)) > 2 and "esp" not in operands:
                found[f"number {value}"] += 1
    return found


@cache
def calls_of_rows() -> dict[int, frozenset[str]]:
    return {}


def calls_of(row: Row) -> frozenset[str]:
    known = calls_of_rows()
    if id(row) not in known:
        calls = Counter()
        count_calls(row.tree, calls)
        known[id(row)] = frozenset(calls)
    return known[id(row)]


# commands -------------------------------------------------------------------------------------------------------------------------

def group(there: Debug | None) -> int:
    """The order of --todo: what 2002 has otherwise, what it does not have, what is settled but for macros."""
    return {DIFFERS: 0, SETTLED: 2}.get(there.state if there else UNKNOWN, 1)


def show(args: argparse.Namespace) -> int:
    wanted = chosen(args.target)
    debug, items, similar, settled = comparisons(wanted), [], 0, 0
    for file, functions in wanted:
        for one in functions:
            row, there = ledger(file).get(one["title"]), debug.get((one["file"], one["body"][2]))
            is_read = row is not None and row["hash"] == mark(one)
            if not (is_read and args.todo):
                items.append((file, one, there, f"read: {row['note']}" if is_read else "changed since it was read" if row else "not read"))
    if args.todo:
        items.sort(key=lambda item: group(item[2]))
    for file in dict.fromkeys(file for file, *_ in items) if args.todo else [file for file, _ in wanted]:
        print_lost(file)
    for file, one, there, state in items:
        unit = owner()[file]
        found, getters = hits(unit, one, args.least), reads(one)
        if there and there.state != ALONE and not args.equal:       # 2002 says where something is lost, and only a macro leaves no call
            found = [hit for hit in found if hit.owners[0].kind == "macro" and there.settles(hit.line, hit.end)]
            getters = []
        if args.todo and group(there) == 2 and not found:
            settled += 1
            continue
        print(f"{one['title']}  {one['file']}:{one['line']}  {there.text() if there else UNKNOWN + ' in 2002'}  {state}")
        for line in lacking(unit).get((one["file"], one["line"]), lacking(unit).get((one["file"], one["body"][2]), [])):
            print(f"      {line}")
        text = scan.texts()[ROOT / one["file"]].split("\n")
        print_places(unit, one, there, text)
        similar += len(found)
        for hit in found:
            print(f"  {hit.line:>5}{f'-{hit.end}' if hit.end != hit.line else '':<6} {hit.weight:4.1f} {hit.form:<10} "
                  f"{hit.owners[0].title()}{f' and {len(hit.owners) - 1} more' if len(hit.owners) > 1 else ''}"
                  f"{hit.owners[0].near(unit)}")
            print(f"{'':>12} | {text[hit.line - 1].strip()}{'   also ' + ', '.join(hit.inside) if hit.inside else ''}")
        for first, last, others in sorted(repeated().get(one["file"].rpartition("/")[2], [])):
            if one["line"] <= first and last <= one["end"] and not (there and there.settles(first, last)):
                print(f"  {first:>5}-{last:<5}        repeated   the same statements: {others}")
        for line, member, getter in getters:
            print(f"  {line:>5}       {'':4} getter     {getter} reads {patterns.last(member)}")
    if settled:
        print(f"[{settled} functions have the size and the calls of 2002: nothing is lost in them, and no macro fits]")
    if similar:
        print("[a place that only looks like a helper is wrong nine times out of ten. Fastest first: write the call and build the unit "
              "(`homm4 build --fast UNIT`); a function\n that was equal and falls refutes it, unless the helper's own form is wrong. One that "
              "stays equal is open and not proven: leave the source as it is.]")
    return 0


def print_lost(file: str) -> None:
    """The inline functions that 2002 has first in this unit and that its object of ours lacks."""
    unit = file.removesuffix(".cpp")
    if file.endswith(".h") or debug_link.nearest(unit) is None:
        return
    judged = {row["function"]: row for row in tsv.read(LOST) if row["unit"] == unit}
    spelled = brief.spelled(sorted(calls.names(unit).lost))
    for name, text in sorted(spelled.items(), key=lambda item: item[1]):
        row = judged.get(text)
        if row and row["state"] in SETTLED_LOST or not row and "std@@" in name:
            continue
        print(f"2002 has it here, we do not: {text}  {row['state'] + ': ' + row['note'] if row else 'nobody has looked for it'}")


def print_places(unit: str, function: dict, there: Debug | None, text: list[str]) -> None:
    """Each place of the function that 2002 has otherwise; for a call that only 2002 has, the functions that fit."""
    if not there or there.state != DIFFERS:
        return
    fitting = {(at, distance): calls.fitting(unit, distance, there.calls)[:40] for at, place in enumerate(there.places) for distance in place.lacks()}
    spelled = brief.spelled(sorted({name for found in fitting.values() for _, name, _ in found}
                                   | {name for place in there.places for _, name in place.here if name}))
    alike = [(hit.line, hit.end, row.name) for hit in hits(unit, function, 1.0) for row in hit.owners] if fitting else []
    for at, place in enumerate(there.places):
        here = " ".join(f"{distance:#x}" for distance, _ in place.here)
        names = [spelled.get(name) or "the end" for _, name in place.here]
        many = len(place.there) - len(place.here)
        what = f"{many:+d} call{'s' * (abs(many) > 1)}, " if many else ""
        behind = f"in front of {names[-1]}" if many >= 0 else f"ours calls {', '.join(names)}"
        print(f" *{place.line:>5}{f'-{place.end}' if place.end != place.line else '':<6} {place.more:+5d}  {what}"
              f"{' '.join(map(hex, place.there))} there, {here} here, {behind}{'   ' + place.sign() if place.sign() else ''}")
        print(f"{'':>12} | {text[place.line - 1].strip()}")
        for distance in dict.fromkeys(place.lacks()):
            found = {}
            for weight, name, why in fitting[at, distance]:
                called = without_arguments(spelled[name])
                stands = any(line <= place.end and end >= place.line and called == row for line, end, row in alike)
                new = (weight + 3 * stands, f"{spelled[name]} ({why}{', its text stands here' if stands else ''}"
                                                   f"{', 2002 has it here first' if name in calls.names(unit).lost else ''})")
                found[calls.family(name)] = max(new, found.get(calls.family(name), new))
            found = [one for weight, one in sorted(found.values(), reverse=True)[:5] if weight >= 1.1]
            if not place.sign():
                print(f"{'':>12}   {distance:#x} fits " + ("; ".join(found) or "nothing that this unit calls: a local with a constructor, or a helper that we do not know"))
    for name, (first, last) in {name: (first, last) for first, last, name in reversed(there.one_call)}.items():
        print(f" *{first:>5}-{last:<5}        one call   in 2002, and ours calls all that this calls: {brief.spelled([name])[name]}")


def show_rows(names: list[str]) -> int:
    data = database()
    for name in names:
        found = [row for row in data["rows"] if name == row.name or row.name.endswith("::" + name)] or die(f"no row {name}")
        for row in found:
            print(row.title())
            print(f"  {row.signature}  {{ {row.body if row.body != '-' or not row.tree else '...'} }}  first {row.first}  cost {row.cost}  {row.note}")
            if row.tree:
                for form in patterns.forms(row, row.tree):
                    print(f"  {form.weight:4.1f} {form.form:<10} {' ; '.join(map(render, form.trees))}")
        users = data["users"].get(found[0].name, [])
        print(f"  called by {', '.join(users[:20]) or 'none'}{f' and {len(users) - 20} more' if len(users) > 20 else ''}")
    return 0


def render(node: list) -> str:
    kind, attribute, _, *children = node
    inner = list(map(render, children))
    if kind == ".":
        return f"{inner[0]}.{patterns.last(attribute)}"
    if kind in ("call", "ctor"):
        return f"{patterns.last(attribute)}({', '.join(inner)})"
    if kind == "{}":
        return "{ " + "; ".join(inner) + " }"
    if kind == "decl":
        return " = ".join([attribute, *inner])
    if kind == "?:":
        return f"({inner[0]} ? {inner[1]} : {inner[2]})"
    if kind == "[]":
        return f"{inner[0]}[{inner[1]}]"
    if not kind[0].isalpha() and len(inner) >= 2:
        return f"({f' {kind} '.join(inner)})"
    if not kind[0].isalpha() and inner:
        return f"{kind}{inner[0]}"
    if kind == "$" or not inner:
        return f"{kind if kind == '$' else ''}{attribute or kind}" + (f"({', '.join(inner)})" if inner else "")
    return f"{kind}({', '.join(inner)})" if kind != "nz" else inner[0]


def enter(args: argparse.Namespace) -> int:
    if args.replace and (not args.note or any(files_of(target) for target in args.target)):
        die("--replace drops the note that stands there: name the function and give the new one with --note")
    wanted, named, count = defaultdict(dict), set(), Counter()
    for target in args.target:
        found = chosen([target])
        if not files_of(target) and len(titles := [one["title"] for _, functions in found for one in functions]) > 1:
            die(f"{target} is {len(titles)} functions, and a note is about one. Name those that you have read:\n"
                + "\n".join(f"  '{title}'" for title in titles))
        for file, functions in found:
            wanted[file] |= {one["title"]: one for one in functions}
            if not files_of(target):
                named |= {(file, one["title"]) for one in functions}
    for file, functions in wanted.items():
        have = ledger(file)
        for title, one in functions.items():
            old, note = have.get(title), args.note or "-"
            if old and old["hash"] == mark(one):
                if not (args.again or (file, title) in named):
                    count["left alone"] += 1
                    continue
            if old and note == "-" and old["hash"] == mark(one):
                note = old["note"]
            elif old and not args.replace:
                note = with_former(note, old["note"])
            count["renewed" if old else "new"] += 1
            have[title] = dict(zip(READ, [title, mark(one), note]))
        now = {one["title"] for one in functions_of(file)}
        count["gone from the source"] += len(have.keys() - now)
        tsv.write(LEDGER / f"{file}.tsv", READ, [[row[name] for name in READ] for name, row in sorted(have.items()) if name in now],
                  "Functions that somebody has read beside the database of inlines: `homm4 sema inlines --read`.")
    counts = ", ".join(f"{count[what]} {what}" for what in ("new", "renewed", "left alone", "gone from the source"))
    print(f"[{', '.join(wanted)}: {counts}]")
    return 0


def with_former(note: str, former: str) -> str:
    """The new note and behind it the one of before, which says what was tried; the same words are not said twice."""
    if former == "-":
        return note
    if note == "-":
        return former if former.startswith("before: ") else f"before: {former}"
    return former if former == note or former.startswith(f"{note}; before: ") else f"{note}; before: {former}"


@cache
def counted_in() -> dict[tuple[str, str], str]:
    """(file, function) -> the unit whose debug object says how it compares, as --progress found it."""
    return {(row["file"], row["function"]): row["unit"] for row in tsv.read(STATE) if row["unit"] != "-"} if STATE.is_file() else {}


def progress(args: argparse.Namespace) -> int:
    """Every function of the game: settled by 2002, or left to read."""
    states, rows, total, left = calls.collect(), [], Counter(), Counter()
    changed = {name for unit in scan.units() if (nearest := debug_link.nearest(unit)) for name in nearest[1]}
    for functions in trees.every(list(scan.units())).values():
        for one in functions:
            file = one["file"].rpartition("/")[2]
            state, places, more, unit = states.get((one["file"], one["body"][2]), (UNKNOWN, 0, 0, "-"))
            if state == UNKNOWN:
                state = "its file has changed" if one["file"] in changed else "in no debug object"
            row = ledger(file).get(one["title"])
            is_read = row is not None and row["hash"] == mark(one)
            rows.append((file, one["title"], one["line"], state, places, more, unit, "yes" if is_read else "no"))
            total[state] += 1
            if state != SETTLED and not is_read:
                left[file, state] += 1
    tsv.write(STATE, ["file", "function", "line", "state", "places", "with more calls there", "unit", "read"], rows)
    print(f"{'functions':>9}{'not read':>10}")
    for state, count in total.most_common():
        unread = sum(number for (_, what), number in left.items() if what == state)
        print(f"{count:>9}{unread if state != SETTLED else '-':>10}  {state}")
    print(f"[{len(rows)} functions; {sum(left.values())} left to read; {STATE.relative_to(ROOT)}]")
    return 0


def places_of(job: tuple[str, float]) -> list[tuple]:
    unit, least = job
    debug, found = beside(unit), []
    for one in trees.read(unit):
        there = debug.get((one["file"], one["body"][2]))
        places = [(hit.line, hit.end, hit.weight, hit.form, hit.owners[0]) for hit in hits(unit, one, least)]
        places += [(line, line, 2.0, "getter", next(row for row in database()["rows"] if row.name == getter)) for line, _, getter in reads(one)]
        for line, end, weight, form, row in places:
            state = ("as in 2002" if there.settles(line, end) else "not as long in 2002" if there.differs(line, end) else "not in 2002") \
                if there else "unknown"
            found.append((unit, one["title"], one["file"], line, weight, form, row.name, row.origin, row.kind, row.evidence, state))
    return found


def all_places(args: argparse.Namespace) -> int:
    database()
    with ProcessPoolExecutor(scan.JOBS) as pool:
        found = [place for part in pool.map(places_of, [(unit, args.least) for unit in scan.units()], chunksize=4) for place in part]
    path = ROOT / "build/inlines-places.tsv"
    tsv.write(path, ["unit", "function", "file", "line", "weight", "form", "row", "origin", "kind", "evidence", "2002"], found)
    print(f"{'places':>8}{'functions':>11}{'rows':>7}")
    for state in ("as in 2002", "not as long in 2002", "not in 2002", "unknown"):
        own = [one for one in found if one[10] == state]
        print(f"{len(own):>8}{len({one[1:3] for one in own}):>11}{len({one[6] for one in own}):>7}  {state}")
    print(f"[{len(found)} places, {path.relative_to(ROOT)}]")
    return 0


REPEATS = ROOT / "build/inlines-repeats.tsv"


@cache
def repeated() -> dict[str, list[tuple[int, int, str]]]:
    """Name of a file -> the runs in it that 2002 does not show to be copied text: (first line, last line, where else)."""
    found = defaultdict(list)
    for row in tsv.read(REPEATS) if REPEATS.is_file() else []:
        if row["as in 2002"] == "0":
            for place in (places := row["where"].split()):
                file, _, lines = place.partition(":")
                first, _, last = lines.partition("-")
                others = [one for one in places if one != place]
                found[file].append((int(first), int(last), ", ".join(others[:5]) + (f" and {len(others) - 5} more" if len(others) > 5 else "")))
    return found


def repeats(args: argparse.Namespace) -> int:
    """Runs of statements that stand in three or more places of two or more functions, longest and most frequent first."""
    groups, state, seen = defaultdict(list), {}, set()
    for unit, functions in trees.every(list(scan.units())).items():
        debug = beside(unit)
        for one in functions:
            if (one["file"], one["line"]) in seen:
                continue
            seen.add((one["file"], one["line"]))
            there = debug.get((one["file"], one["body"][2]))
            for run in patterns.runs(one["body"]):
                place = one["file"].rpartition("/")[2], run[0][2], patterns.lowest(run[-1])
                groups[patterns.anonymous(run)].append((place, one["name"], sum(map(patterns.weight, run))))
                state[place] = "unknown" if not there else "as in 2002" if there.settles(*place[1:]) else "not in 2002" \
                    if there.state != DIFFERS else "not as long in 2002"
    found, covered = [], set()
    for places in sorted(groups.values(), key=lambda one: (-len(one) * one[0][2], one[0][0])):
        if len(places) < 3 or len({name for _, name, _ in places}) < 2:
            continue
        lines = {(place[0], line) for place, _, _ in places for line in range(place[1], place[2] + 1)}
        if len(lines & covered) > 0.6 * len(lines):
            continue
        covered |= lines
        states = Counter(state[place] for place, _, _ in places)
        found.append((len(places), len({place[0] for place, _, _ in places}), places[0][2], states["as in 2002"],
                      states["not as long in 2002"], states["not in 2002"], states["unknown"],
                      " ".join(f"{file}:{line}-{end}" for (file, line, end), _, _ in places)))
    path = REPEATS
    tsv.write(path, ["places", "files", "weight", "as in 2002", "not as long", "not in 2002", "unknown", "where"], found)
    print(f"[{len(found)} runs; {sum(one[3] == one[0] for one in found)} are as in 2002 everywhere and so copied text or macros; {path.relative_to(ROOT)}]")
    return 0


def named_in_2002(unit: str) -> dict[tuple[str, int], list[str]]:
    """(file, line of the opening brace) -> the decorated names of our debug object."""
    found = defaultdict(list)
    if (nearest := debug_link.nearest(unit)) is not None:
        for symbol, path, line in claims.functions(shape.object_of(unit)):
            if path and str(path.relative_to(ROOT)) not in nearest[1]:
                found[str(path.relative_to(ROOT)), claims.brace(path, line)].append(shape.plain(symbol.name))
    return dict(found)


def absent(ours: set[str], shapes: list[shape.Shape]) -> list[Row]:
    """The helpers of 2002 that no source of ours defines: no instance of a template, nothing of the library or the compiler."""
    spelled, found = brief.undecorated([one.name for one in shapes]), {}
    classes = {name.rpartition("::")[0] for name in ours}
    for one in shapes:
        text = re.sub(r"\b(class|struct|enum) ", "", spelled[one.name])
        name = without_arguments(text)
        class_, _, member = name.rpartition("::")
        made = member in (patterns.last(class_), "operator=", f"~{patterns.last(class_)}")
        if name in ours or made or name.startswith(("std::", "?", "_", "@", "operator")) or "::operator " in name or re.search(r"[`'\[]|\bstd$", name) or name in found:
            continue
        found[name] = Row(name, "static" if one.kind == "static" else "member" if class_ in classes else "inline", "game", "-", "2002",
                          brief.short(text), "-", "-", one.unit, "-",
                          f"{ABSENT}; {one.sizes[-1]} bytes and {len(one.calls)} calls without optimization")
    return list(found.values())


def without_arguments(text: str) -> str:
    """`a<b>::c<d>(e)` is a::c."""
    name, depth = "", 0
    text = text.replace("operator->", "operator-}").replace("operator<", "operator{").replace("operator>", "operator}")
    for one in text:
        if one == "(" and not depth and not name.endswith("operator"):
            break
        depth += (one == "<") - (one == ">")
        if not depth and one != ">":
            name += one
    return name.replace("{", "<").replace("}", ">")


def enter_costs(costs: dict[tuple[str, int], set[int]]) -> int:
    """(name of the file, line of the opening brace) -> costs of a function there; a template has one for each instance."""
    found = {}
    for row in database()["rows"]:
        if row.origin == "game" and row.tree:
            if cost := costs.get((row.home.partition(":")[0].rpartition("/")[2].lower(), row.tree[2])):
                found[row.name, row.signature] = str(min(cost)) if len(cost) == 1 else f"{min(cost)}-{max(cost)}"
    rows = tsv.read(GAME)
    for row in rows:
        row["cost"] = found.get((row["name"], row["signature"]), row["cost"])
    tsv.write(GAME, HEADER, [[row[name] for name in HEADER] for row in rows], BANNER)
    refresh()
    return sum(row["cost"] != "-" for row in rows)


def write(args: argparse.Namespace) -> int:
    lacking = [unit for unit in scan.units() if (nearest := debug_link.nearest(unit)) is None or nearest[1]]
    if lacking:
        die(f"{len(lacking)} units have no debug object that was made from the source as it is, so their functions would lose the proof of "
            f"2002: {' '.join(lacking[:NAMED])}{' ...' * (len(lacking) > NAMED)}. `homm4 debug-map UNIT...` makes some here, "
            f"`homm4 debug-map --renew` all of them in the checkout of the main branch")
    units = trees.every(list(scan.units()))
    with ProcessPoolExecutor(scan.JOBS) as pool:
        compiled = defaultdict(list)
        for part in pool.map(named_in_2002, list(scan.units()), chunksize=8):
            for place, names in part.items():
                compiled[place] += names
    _, common = shape.debug_shapes()
    there = {shape.plain(one.name): one for one in tables.shapes()} | common
    paired, rows = set(), game_rows(units)
    gone = take_over(rows, tsv.read(GAME) if GAME.is_file() else [])
    for row in rows:
        function = row.text
        names = compiled.get((function["file"], function["body"][2]), [])
        found = [there[name] for name in names if name in there]
        paired |= set(names)
        row.evidence, row.first = ("2002", found[0].unit) if found else ("ours", "-")
        row.body = text_of(function)
        row.uses = "-"
    rows += absent({row.name for row in rows}, [one for one in tables.shapes() if one.kind in ("inline", "static")
                                                and shape.plain(one.name) not in paired])
    tsv.write(GAME, HEADER, [row.fields() for row in sorted(rows, key=lambda row: (row.name, row.signature, row.home))],
              BANNER)
    refresh()
    print(f"[{len(rows)} rows: {dict(Counter(row.kind for row in rows))}; {sum(row.evidence == '2002' for row in rows)} in the map of 2002]")
    for row in gone:
        print(f"[its function is gone, and with it the note: {row['name']}, {row['signature']}: {row['note']}]")
    return 0


def options(parser: argparse.ArgumentParser) -> None:
    """Those of `homm4 sema inlines`."""
    parser.add_argument("target", nargs="+")
    parser.add_argument("--least", type=float, default=LEAST)
    parser.add_argument("--by", help=argparse.SUPPRESS)      # the ledger once had a column for the reader; the option is ignored
    parser.add_argument("--note")
    for name in ("--equal", "--todo", "--row", "--read", "--again", "--replace"):
        parser.add_argument(name, action="store_true")
    parser.set_defaults(run=lambda args: show_rows(args.target) if args.row else enter(args) if args.read else show(args))


def remake(args: argparse.Namespace) -> int:
    print(f"[{len(refresh()['rows'])} rows]")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 inlines", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--least", type=float, default=LEAST)
    what = parser.add_mutually_exclusive_group(required=True)
    for name, run in (("--refresh", remake), ("--write", write), ("--places", all_places), ("--repeats", repeats),
                      ("--progress", progress)):
        what.add_argument(name, dest="run", action="store_const", const=run)
    args = parser.parse_args(argv)
    return args.run(args)
