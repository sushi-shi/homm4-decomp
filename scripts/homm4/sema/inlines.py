"""homm4.sema.inlines - every inline function and macro, and the places where one of them may be written out by hand.

  homm4 sema inlines TARGET...       a unit (its source and the header of the same name), a file or a function (`class::name`). Every
                                     function of it with the rows of the database that could stand in it, by line. The first line of
                                     a function says how it compares with 2002 and who has read it
      --least N                      rows of less weight are left out (3); a member, a call or a rare number counts 2, an operator 1
      --equal                        also places in code that has the length and the calls of 2002: it was written out then, too
      --todo                         only functions that nobody has read as they are now
      --row                          the targets are rows: what they are, their forms, who calls them
      --read --by WHO [--note TEXT]  writes to the ledger that WHO has read these functions
  homm4 inlines --refresh            the database again, after a helper has changed or come in
  homm4 inlines --write              config/inlines/game.tsv from the source, the objects of the debug build and its map
  homm4 inlines --places             the places of the whole game, counted and listed; with --least. It compiles nothing: a unit whose
                                     debug object is missing or older than its source counts as unknown
  homm4 inlines --repeats            the other direction: runs of statements that come three times or more and have no helper, with how
                                     many of the places have the length and the calls of 2002 (there they were written out)
  homm4 inlines --progress           how many functions of each unit have been read

    src/ include/ --trees--> build/trees/ --\
    config/inlines/*.tsv ---------------------+--> build/inlines.bin (rows, forms, uses) --> text
    config/inlines/read/FILE.tsv    the ledger, one table for each source and header; a function that changed counts as not read

A place is a question and not an answer. What decides, in this order: the distances of the calls in 2002 (`2002: +5` is a function
that was five bytes longer there; `*` marks a line between two calls that are not as far apart there: write the call and ask
`homm4 sema shape FUNCTION`; "one call" is the strongest sign: the calls of a function of this object, in its order, where 2002 has a
single one), then the budget of the inliner (does the function stay as it is with the call?), then code that does a
thing twice.

The map of 2002 holds every inline function that the game used then, since nothing was copied into its caller: it has `std::_cpp_min`
and `std::_cpp_max`, and neither a clamp nor a lerp nor a rotation. So a helper that it does not have is a macro, or came with
Complete. Values are held between two bounds in three different ways by functions that are exact, so that was no macro either.
"repeated" names the other places of the same statements (after `homm4 inlines --repeats`). They may differ from 2002 for
another reason: a called function that got a parameter, like `ok_dialog`, moves every place that calls it.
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

from homm4.cleanliness import patterns, scan, trees
from homm4.compare import normalize, report
from homm4.compile import claims, cc
from homm4.core import coff, cpp_tokens, tables, tsv
from homm4.core.project import ROOT, sources
from homm4.sema import brief, listing, shape
from homm4.sema.function import Function, Index, die, source_map

TABLES = ROOT / "config/inlines"
GAME = TABLES / "game.tsv"
LEDGER = TABLES / "read"
DATABASE = ROOT / "build/inlines.bin"
HEADER = ["name", "kind", "origin", "home", "evidence", "signature", "body", "cost", "first", "uses", "note"]
READ = ["name", "hash", "by", "note"]
LEAST = 3.0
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


def game_rows(units: dict[str, list[dict]], known: dict[tuple[str, str], dict[str, str]]) -> list[Row]:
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
            old = known.get((one["name"], one["signature"]), {})
            rows.append(Row(one["name"], kind, "game", home, old.get("evidence", "ours"), one["signature"], "", old.get("cost", "-"),
                            old.get("first", "-"), str(calls[one["name"]]), old.get("note", "-"), one["body"]))
            rows[-1].text = one
    return rows


def count_calls(node: list, calls: Counter) -> None:
    if node[0] in ("call", "ctor", "fn"):
        calls[f"{node[1]}::{patterns.last(node[1])}" if node[0] == "ctor" else node[1].partition("{")[0]] += 1
    for child in node[3:]:
        count_calls(child, calls)


def collected_rows() -> list[Row]:
    """The rows of the other tables, their bodies read by clang."""
    rows = [Row(*(row[name] for name in HEADER)) for path in sorted(TABLES.glob("*.tsv")) if path != GAME for row in tsv.read(path)]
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
    known = {(row["name"], row["signature"]): row for row in tsv.read(GAME)} if GAME.is_file() else {}
    rows = game_rows(units, known) + collected_rows()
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

@dataclass
class Debug:
    """A function beside the debug build of 2002."""
    verdict: str
    more: int                       # bytes, there
    lines: frozenset[int]           # of our source, in stretches that are not as long there
    one_call: tuple[tuple[int, int, str], ...] = ()     # lines where it has one call and ours what these functions call

    def settles(self, line: int, end: int) -> bool:
        """These lines have the length and the calls that they had in 2002: what they write out was written out then."""
        return self.verdict == shape.EQUAL or self.verdict in (shape.SIZE, shape.CALLS) and not self.differs(line, end)

    def differs(self, line: int, end: int) -> bool:
        return any(line <= one <= end for one in self.lines)

    def text(self) -> str:
        if self.verdict == shape.EQUAL:
            return "as in 2002"
        if self.verdict in (shape.SIZE, shape.CALLS):
            return f"2002: {self.more:+d}" if self.more else "2002: as long, other calls"
        return "2002: " + self.verdict


def beside(unit: str) -> dict[tuple[str, int], Debug]:
    """(file, line of the opening brace) -> its comparison."""
    if not (cc.DEBUG / f"{unit}.obj").is_file():
        return {}
    object_ = shape.object_of(unit)
    where = {symbol.name: (str(path.relative_to(ROOT)), line) for symbol, path, line in claims.functions(object_) if path}
    found, helpers = {}, defaultdict(list)
    for one in shape.compiled(object_):
        # a virtual function called through a pointer class is no sign of anything
        if one.name in where and any(not name.startswith(("__chkesp", "??B", "??C", "??D")) for name in shape.within(one)):
            helpers[shape.within(one)].append(one.name)
    for row in shape.rows(unit):
        if row.ours is None or row.name not in where:
            continue
        lines, more, one_call = set(), 0, []
        if stretches := shape.apart(row):
            more = row.debug.sizes[-1] - row.ours.size if row.verdict == shape.SIZE else 0
            source = source_map(object_, row.name)
            for start, end, _ in stretches:
                if source:
                    lines |= {statement.line for statement in source.active_at(start)}
                    lines |= {statement.line for statement in source.statements if start < statement.offset < end}
            for start, end, names in shape.written_out(row, helpers):
                if source and (first := source.active_at(start)) and (last := source.active_at(end)):
                    one_call.append((first[0].line, last[0].line, " or ".join(brief.undecorated(names).values())))
        old = found.get(where[row.name])
        if old is None or old.verdict != shape.EQUAL:       # one instance of a template that is equal is enough
            found[where[row.name]] = Debug(row.verdict, more, frozenset(lines), tuple(one_call))
    return found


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


def chosen(targets: list[str]) -> list[tuple[str, list[dict]]]:
    """(file, functions) that the targets mean. A unit is its source and the header of the same name."""
    found = []
    for target in targets:
        name = target.rpartition("/")[2]
        files = [file for file in ([name] if "." in name else [f"{name}.cpp", f"{name}.h"]) if file in owner()]
        if files:
            found += [(file, functions_of(file)) for file in files]
            continue
        word = re.compile(rf"\b{re.escape(target.rpartition('::')[2])}\b")
        for file in sorted(path.name for path, text in scan.texts().items() if path.name in owner() and word.search(text)):
            if own := [one for one in functions_of(file) if one["name"] == target or one["name"].endswith("::" + target)]:
                found.append((file, own))
        if not found:
            die(f"{target}: no unit, file or function with a body has this name")
    return found


def comparisons(wanted: list[tuple[str, list[dict]]]) -> dict[tuple[str, int], Debug]:
    """What 2002 has of these functions. An inline function has its copy in the units that use it: the first one of 2002 is asked."""
    first = {row.home: row.first for row in database()["rows"] if row.first in scan.units()}
    units = {}
    for file, functions in wanted:
        units.setdefault(owner()[file])
        for one in functions:
            if file.endswith(".h") and (unit := first.get(f"{file}:{one['line']}")):
                units.setdefault(unit)
    try:
        shape.make(list(units))
    except SystemExit:
        print("[a debug object cannot be made from the source as it is: what follows compares the last one]")
    return {place: debug for unit in units for place, debug in beside(unit).items()}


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

def show(args: argparse.Namespace) -> int:
    wanted, shown = chosen(args.target), 0
    debug = comparisons(wanted)
    for file, functions in wanted:
        unit, seen, left = owner()[file], ledger(file), 0
        open_ = lacking(unit)
        for one in functions:
            there, row = debug.get((one["file"], one["body"][2])), seen.get(one["title"])
            is_read = row is not None and row["hash"] == mark(one)
            if is_read and args.todo:
                continue
            found, getters = hits(unit, one, args.least), reads(one)
            if there and not args.equal:
                known = [hit for hit in found if there.settles(hit.line, hit.end)]
                left += len(known)
                found = [hit for hit in found if hit not in known]
                getters = [one_ for one_ in getters if not there.settles(one_[0], one_[0])]
            state = f"read by {row['by']}: {row['note']}" if is_read else "changed since it was read" if row else "not read"
            print(f"{one['title']}  {one['file']}:{one['line']}  {there.text() if there else '2002: unknown'}  {state}")
            for line in open_.get((one["file"], one["line"]), open_.get((one["file"], one["body"][2]), [])):
                print(f"      {line}")
            text = scan.texts()[ROOT / one["file"]].split("\n")
            shown += len(found)
            for hit in found:
                star = "*" if there and there.differs(hit.line, hit.end) else " "
                print(f" {star}{hit.line:>5}{f'-{hit.end}' if hit.end != hit.line else '':<6} {hit.weight:4.1f} {hit.form:<10} "
                      f"{hit.owners[0].title()}{f' and {len(hit.owners) - 1} more' if len(hit.owners) > 1 else ''}"
                      f"{hit.owners[0].near(unit)}")
                print(f"{'':>12} | {text[hit.line - 1].strip()}{'   also ' + ', '.join(hit.inside) if hit.inside else ''}")
            for first, last, names in there.one_call if there else ():
                print(f" *{first:>5}-{last:<5}        one call   in 2002, and ours calls all that this calls: {brief.short(names)}")
            for first, last, others in sorted(repeated().get(one["file"].rpartition("/")[2], [])):
                if one["line"] <= first and last <= one["end"]:
                    print(f"  {first:>5}-{last:<5}        repeated   the same statements: {others}")
            for line, member, getter in getters:
                star = "*" if there and line in there.lines else " "
                print(f" {star}{line:>5}       {'':4} getter     {getter} reads {patterns.last(member)}")
        for row in database()["rows"]:
            if file == f"{row.first}.cpp" and row.body == "-" and row.origin == "game" and row.tree is None:
                print(f"first used here in 2002, and we have none: {row.signature}  [{row.kind}, {row.note.partition('; ')[2]}]")
        if left:
            print(f"[{file}: {left} places in code that is as long as in 2002, with the same calls, are not shown; --equal shows them]")
    if shown:
        print("[five of nine places were wrong in the first units. Fastest first: write the call and build the unit (`homm4 build --fast UNIT`); a "
              "function\n that was equal and falls refutes it, unless the helper's own form is wrong. Then `homm4 sema shape FUNCTION`: the "
              "call must bring the sizes of 2002\n nearer. One that stays equal in both is open and not proven: leave the source as it is.]")
    return 0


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
    if not args.by:
        die("--read wants --by WHO")
    for file, functions in chosen(args.target):
        have = ledger(file)
        for one in functions:
            have[one["title"]] = dict(zip(READ, [one["title"], mark(one), args.by, args.note or "-"]))
        now = {one["title"] for one in functions_of(file)}
        tsv.write(LEDGER / f"{file}.tsv", READ, [[row[name] for name in READ] for name, row in sorted(have.items()) if name in now],
                  "Functions that somebody has read beside the database of inlines: `homm4 sema inlines --read`.")
        print(f"[{file}: {len(functions)} functions entered]")
    return 0


def progress(args: argparse.Namespace) -> int:
    done, total = Counter(), Counter()
    for functions in trees.every(list(scan.units())).values():
        for one in functions:
            file = one["file"].rpartition("/")[2]
            total[file] += 1
            row = ledger(file).get(one["title"])
            done[file] += row is not None and row["hash"] == mark(one)
    for file in sorted(done):
        if done[file]:
            print(f"{file:<44}{done[file]:>5} of {total[file]}")
    print(f"[{done.total()} of {total.total()} functions read]")
    return 0


def places_of(job: tuple[str, float]) -> list[tuple]:
    unit, least = job
    object_ = cc.DEBUG / f"{unit}.obj"
    current = object_.is_file() and object_.stat().st_mtime >= scan.units()[unit].stat().st_mtime
    debug, found = beside(unit) if current else {}, []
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
        object_ = cc.DEBUG / f"{unit}.obj"
        debug = beside(unit) if object_.is_file() and object_.stat().st_mtime >= scan.units()[unit].stat().st_mtime else {}
        for one in functions:
            if (one["file"], one["line"]) in seen:
                continue
            seen.add((one["file"], one["line"]))
            there = debug.get((one["file"], one["body"][2]))
            for run in patterns.runs(one["body"]):
                place = one["file"].rpartition("/")[2], run[0][2], patterns.lowest(run[-1])
                groups[patterns.anonymous(run)].append((place, one["name"], sum(map(patterns.weight, run))))
                state[place] = "unknown" if not there else "as in 2002" if there.settles(*place[1:]) else "not in 2002" \
                    if there.verdict not in (shape.SIZE, shape.CALLS) else "not as long in 2002"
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
    if (cc.DEBUG / f"{unit}.obj").is_file():
        for symbol, path, line in claims.functions(shape.object_of(unit)):
            if path:
                found[str(path.relative_to(ROOT)), line].append(shape.plain(symbol.name))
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
                          f"not in our source; {one.sizes[-1]} bytes and {len(one.calls)} calls without optimization")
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
    units = trees.every(list(scan.units()))
    with ProcessPoolExecutor(scan.JOBS) as pool:
        compiled = defaultdict(list)
        for part in pool.map(named_in_2002, list(scan.units()), chunksize=8):
            for place, names in part.items():
                compiled[place] += names
    _, common = shape.debug_shapes()
    there = {shape.plain(one.name): one for one in tables.shapes()} | common
    old = {(row["name"], row["signature"]): row for row in tsv.read(GAME)} if GAME.is_file() else {}
    paired, rows = set(), game_rows(units, old)
    for row in rows:
        function = row.text
        names = compiled.get((function["file"], function["body"][2]), [])
        found = [there[name] for name in names if name in there]
        paired |= set(names)
        row.evidence, row.first = ("2002", found[0].unit) if found else ("ours", "-")
        row.body = text_of(function)
        row.uses, row.note = "-", old.get((row.name, row.signature), {}).get("note", "-")
    rows += absent({row.name for row in rows}, [one for one in tables.shapes() if one.kind in ("inline", "static")
                                                and shape.plain(one.name) not in paired])
    tsv.write(GAME, HEADER, [row.fields() for row in sorted(rows, key=lambda row: (row.name, row.signature, row.home))],
              BANNER)
    refresh()
    print(f"[{len(rows)} rows: {dict(Counter(row.kind for row in rows))}; {sum(row.evidence == '2002' for row in rows)} in the map of 2002]")
    return 0


def options(parser: argparse.ArgumentParser) -> None:
    """Those of `homm4 sema inlines`."""
    parser.add_argument("target", nargs="+")
    parser.add_argument("--least", type=float, default=LEAST)
    parser.add_argument("--by")
    parser.add_argument("--note")
    for name in ("--equal", "--todo", "--row", "--read"):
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
