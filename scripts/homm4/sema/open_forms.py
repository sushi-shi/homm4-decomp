"""homm4 sema open - the functions that the debug build of 2002 has in another form, and what was tried with each.

    homm4 sema open [UNIT...]            what is left, in these units or in all, with the last note of each function
    homm4 sema open --clue NAME          only the open functions with a length that had a known cause elsewhere (homm4.sema.clues)
    homm4 sema open --write-readme       the same as docs/todos/debug-forms.md
    homm4 debug-map --versions           writes config/retail/older-versions.tsv (homm4.build.older)

    the debug objects, symbols/shapes.tsv --shape.py--> equal, or other calls or another size --+
    config/inlines/read/FILE.tsv ---------------------> what somebody tried --------------------+--> the list, the page
    config/reviews/absent.tsv, inlines/lost.tsv ------> what our source lacks ------------------+
    config/retail/older-versions.tsv -----------------> whether Complete can have changed it ---+

A function that differs from 2002 is our mistake or a change of Complete. A copy without the change, compiled and equal, settles it. The
newest part of the note, in front of "; before: ", says how far it is:

    changed     "tried DATE: without the question for the expansion: equal"        Complete's own change is known; "compiled ...: equal" too
                "changed: the version field is Complete's"                         said by hand, where a release or a class proves it Complete's
    explained   "explained: compiled with a call whose answer nobody reads: equal"  a call, a block or a version of the debug build alone, which we
                cannot write, so our source does not have it. A local that nothing reads goes into the source instead
    tried       "tried DATE: two locals more (+6), the loop from the back (one call too many)"      no form was equal, and no idea is left
    ideas       "tried DATE: ...; untried: the point as a temporary in the call", or words about the difference and no trial
    never       "not looked at", "-" or no note
    class       the compiler makes the function, a destructor, a copy or `=`. Its members and bases decide, so it has no row in the ledger.
                Where Complete has code for it, or for another one of the class, that code proves the members: changed. For the others a
                reason stands in config/reviews/debug_map.tsv
    table       the compiler makes it for a variable with a constructor, `_$E12`: a table with other entries, as a rule. Only counted

The debug build has the source of the 1.x versions. So where our text gives the code of 1.0 (March) or 1.1 (July 2002), it did not change, and
the form of 2002 is the one that it should have. With 2.2 (October 2002) alone the add-on can have changed it, and without all three Complete, too.
"""
from __future__ import annotations

import argparse
import inspect
import re
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.build import debug_link
from homm4.cleanliness import scan, trees
from homm4.compile import claims
from homm4.core import shared, tables, tsv
from homm4.core.project import ROOT
from homm4.model import plain
from homm4.sema import brief, clues, inlines, shape, thumb
from homm4.sema.function import Index, die

PAGE = ROOT / "docs/todos/debug-forms.md"
VERSIONS = ROOT / "config/retail/older-versions.tsv"
EQUAL, CHANGED, EXPLAINED, TRIED, IDEAS, NEVER, CLASS, TABLE = STATES = (
    "equal", "changed", "explained", "tried", "ideas", "never", "class", "table")
MEANING = {IDEAS: "looked at, with an idea that nobody compiled", NEVER: "never looked at", TRIED: "tried out, no idea left"}
BEFORE = "; before: "
#: Of a function that Complete copies into every caller, has folded with another or has left out.
NO_ADDRESS = "no address in Complete"
PROVEN = "made by the compiler; Complete's code proves the members of the class"
SOLVED = re.compile(r"(?:compiled|tried|written anew)\b.*?[:,] equal\b(?! but)|equal to the debug build in size and calls(?! but)|^equal to 2002 in size")
LEFT = re.compile(r"\bleft\b|\bopen\b|not known|not explained|unexplained|equal but for|in size and calls but", re.I)
UNTRIED = re.compile(r"\buntried:(?! *(?:none\b|nothing\b|-))", re.I)
#: Rules that explain a function without a note.
ALONE = {clues.LISTENER: "the base t_adventure_frame_listener is of Complete", clues.ARGUMENT: "it hands on a parameter that only Complete has"}
#: A constructor, a destructor or `=` of a class that is no template.
MADE = re.compile(r"\?\?[014](?!\?\$)[^@]+@")
#: Something of the C++ library, or one of its templates.
LIBRARY = re.compile(r"@std@@|^\?\?_|^_")
#: A note that explains a difference by a local that nobody reads.
LOCAL = re.compile(r"\blocals?\b|\bprologue\b|place in the frame")
TRIAL = re.compile(r"\b(?:tried|compiled|written anew)\b", re.I)
NOTHING = re.compile(r"tried [^:]*: nothing\b")


class Form(NamedTuple):
    """A function of ours beside 2002, as one debug object says it."""
    unit: str
    name: str                   # decorated
    file: str                   # "" if the object does not tell
    title: str                  # as the ledger has it, "" if the file has changed since the object was made
    equal: bool
    size: tuple[int, int]       # ours, 2002
    calls: tuple[int, int]
    more: int                   # bytes, in all places together
    rule: str                   # the rule of thumb; "line", "listener" or "argument" if that alone is the difference
    clues: tuple[str, ...]      # lengths with a known cause elsewhere (homm4.sema.clues)
    made: str                   # by the compiler: CLASS, TABLE or ""
    other: bool                 # 2002 has it with other parameters or another result


@dataclass(frozen=True, slots=True)
class Function:
    form: Form
    title: str
    note: str
    state: str

    @property
    def newest(self) -> str:
        return self.note.partition(BEFORE)[0]


def state(note: str) -> str:
    """How far a function is that differs from 2002, by its note. The newest part decides that tells of a trial."""
    parts = [part for part in note.split(BEFORE) if part not in ("", "-")]
    if said := next((said for said in (CHANGED, EXPLAINED) if parts and parts[0].startswith(f"{said}: ")), ""):
        return said
    if parts and UNTRIED.search(parts[0]):
        return IDEAS
    if not (told := [part for part in parts if not part.startswith(("not looked at", "not compiled again"))]):
        return NEVER
    trial = next((part for part in told if (TRIAL.search(part) or SOLVED.search(part)) and not NOTHING.match(part)), "")
    return CHANGED if SOLVED.search(trial) and not LEFT.search(trial) else TRIED if trial else IDEAS


@cache
def shapes_key() -> bytes:
    return shared.digest([(tables.SYMBOLS / "shapes.tsv").read_bytes()]).encode()


def forms(unit: str) -> list[Form]:
    """The functions of a unit's debug object that 2002 has too, kept for all checkouts."""
    if (nearest := debug_link.nearest(unit)) is None:
        return []
    object_, changed = nearest
    key = shared.digest([scan.key(unit).encode(), CODE, shapes_key(),
                         object_.with_name(object_.name + ".key").read_bytes(), " ".join(sorted(changed)).encode()])
    return [Form(*one) for one in shared.kept("forms", unit, key, lambda: compared(unit, changed))]


def compared(unit: str, changed: set[str]) -> list[Form]:
    """All that a unit's object and 2002 have in common, without the library."""
    object_ = shape.object_of(unit)
    titles = {(one["file"], one["body"][2]): one["title"] for one in trees.read(unit)}
    where, written = {}, set()
    for symbol, path, line in claims.functions(object_):
        written.add(symbol.name)
        if path:
            file = str(path.relative_to(ROOT))
            where[symbol.name] = path.name, "" if file in changed else titles.get((file, claims.brace(path, line)), "")
    found, rows = [], [row for row in shape.rows(unit, object_) if row.ours and row.debug and row.used]
    new = shape.new_parameters([row for row in rows if shape.OTHER in row.note])
    for row in rows:
        code = shape.code_of(row, object_)
        places = shape.apart(row)
        lines = shape.lines(row)
        equal = row.verdict == shape.EQUAL or not places and bool(lines) and all(clues.line_only(code, at, more) for at, more in lines)
        made = TABLE if row.ours.kind == "init" else CLASS if row.name not in written else ""
        if made and (equal or made == CLASS and not MADE.match(row.name)) or not made and row.name not in where and LIBRARY.search(row.name):
            continue
        found_clues = tuple(dict.fromkeys(clue for one in places if (clue := clues.of(one, code, one is places[0]))))
        if equal:
            rule = "line" if lines else ""
        elif clues.listener_alone(row, places):
            rule = clues.LISTENER
        elif clues.argument_alone(code, places, new.get(row.name, set())):
            rule = clues.ARGUMENT
        else:
            rule = ", ".join(dict.fromkeys(why or "?" for why in shape.reasons(row, code).values())) or "?"
        found.append(Form(unit, row.name, *where.get(row.name, ("", "")), equal, (row.ours.size, row.debug.sizes[-1]),
                          (len(row.ours.calls), len(row.debug.calls)), sum(abs(one.more) for one in places), rule, found_clues, made, shape.OTHER in row.note))
    return found


#: Taken when the program starts, since somebody can change the files while it runs.
CODE = shared.digest([inspect.getsource(compared).encode(), *(Path(module.__file__).read_bytes() for module in (shape, thumb, clues))]).encode()


@cache
def titled() -> dict[str, list[tuple[str, str]]]:
    """`class::name` without arguments of templates -> (file, title) of the functions of our source."""
    found = defaultdict(list)
    for functions in trees.every(list(scan.units())).values():
        for one in functions:
            found[inlines.without_arguments(one["title"]).rpartition("-::")[2]].append((one["file"].rpartition("/")[2], one["title"]))
    return found


def bare(text: str) -> str:
    """A signature without what two spellers write in another way: `const t_x &` and `t_x const &`, std::, spaces."""
    text = re.sub(r"\b(?:const|class|struct|enum|std::|allocator)\b|std::", "", text)
    return re.sub(r"\s+", "", text)


def outline(signature: str) -> tuple[int, bool]:
    """How many parameters it has, and whether it is const: enough to tell the instance of a template from its neighbours."""
    depth, count, text = 0, 0, signature[len(inlines.without_arguments(signature)):] if "<" not in signature else signature
    inner = text[text.rfind("(", 0, text.rfind(")")) + 1:text.rfind(")")]
    for one in inner:
        depth += (one in "<(") - (one in ">)")
        count += one == "," and not depth
    return count + bool(inner.strip()), text.rstrip().endswith("const")


def place(form: Form, spelling: str) -> tuple[str, str]:
    """(file, title) of a function whose object does not say it, as its source has changed since; ("", spelling) if several fit."""
    spelling = re.sub(r"^\??\w+::", "", spelling) if "%" in form.name else spelling
    found = titled().get(inlines.without_arguments(spelling), [])
    if form.file and (own := [one for one in found if one[0] == form.file]):
        found = own
    if len(found) > 1:
        alike = [one for one in found if bare(one[1]).rpartition("-::")[2] == bare(spelling)]
        found = alike if len(alike) == 1 else [one for one in alike or found if outline(one[1]) == outline(spelling)]
    return found[0] if len(found) == 1 else ("", spelling)


def collect(units: list[str]) -> list[Function]:
    """Every function of these units that 2002 has too, once. An instance of a template that is equal is enough."""
    with ProcessPoolExecutor(scan.JOBS) as pool:
        every = [form for found in pool.map(forms, units, chunksize=4) for form in found]
    spelling = brief.spelled(sorted({form.name for form in every if not form.title and form.made != TABLE}))
    best: dict[tuple[str, str], Form] = {}
    for form in every:
        key = (("", f"{form.name} of {form.unit}") if form.made == TABLE else ("", spelling[form.name]) if form.made else
               (form.file, form.title) if form.title else place(form, spelling[form.name]))
        old = best.get(key)
        if old is None or (form.equal, -form.more) > (old.equal, -old.more):
            best[key] = form
    proven = {class_of(form) for form in best.values() if form.made == CLASS and plain(form.name) in addresses()}
    found = []
    for (file, title), form in best.items():
        if not file and form.equal:
            continue                    # an instance of a template that has several functions of this name
        if form.rule in ALONE:
            found.append(Function(form._replace(file=file), title, ALONE[form.rule], CHANGED))
            continue
        if form.made:
            reason = next((change.reason for change in tables.changes() if any(change.covers(cause, form.unit, form.name)
                           for cause in ("calls", "size"))), PROVEN if form.made == CLASS and class_of(form) in proven else "")
            found.append(Function(form, title, reason, CHANGED if reason else form.made))
            continue
        row = inlines.ledger(file).get(title) if file else None
        note = row["note"] if row else ""
        found.append(Function(form._replace(file=file), title, note, EQUAL if form.equal else state(note)))
    return found


def class_of(form: Form) -> str:
    return form.name[3:].lstrip("?").partition("@@")[0]


@cache
def addresses() -> dict[str, int]:
    """Decorated name -> where Complete has the function."""
    return {plain(name): rva for rva, name in Index().names.items()}


@cache
def versions() -> dict[str, dict[str, str]]:
    """RVA in Complete, or decorated name -> how each of the older programs has the code of our text (homm4.build.older)."""
    return {row.pop("function"): row for row in tsv.read(VERSIONS)}


def code_of(form: Form) -> dict[str, str]:
    name = plain(form.name)
    return versions().get(f"{addresses()[name]:#x}" if name in addresses() else name, {})


def unchanged(form: Form) -> str:
    """The programs that have the code of our text: there 2002 has this text, too."""
    words = {"same": "", "offsets": "offsets in ", "short": "perhaps "}
    found = ", ".join(words[one] + version for version, one in code_of(form).items() if one != "-") or "-"
    return found if plain(form.name) in addresses() else f"{found} ({NO_ADDRESS})"


def doubtful(one: Function) -> bool:
    """Whether it is called a change of Complete, although 1.1 of July 2002 has the code of our text to the byte."""
    return one.state == CHANGED and one.form.rule not in ALONE and code_of(one.form).get("1.1") == "same"


def lacking() -> list[tuple[str, str, str]]:
    """(unit, name, reason) of the functions of 2002 that we do not have and that nobody has explained."""
    lost = tsv.read(ROOT / "config/inlines/lost.tsv")
    return ([(row["unit"], row["name"], row["reason"]) for row in tsv.read(tables.ABSENT) if row["verdict"] == "open"]
            + [(row["unit"], row["function"], row["note"]) for row in lost if row["state"] == "open"])


def unit_of(one: Function) -> str:
    """The unit whose people read it: that of its file, not the first that uses a header."""
    return inlines.owner().get(one.form.file, one.form.unit)


def outdated(units: list[str]) -> list[str]:
    """The units whose debug object was not made from the sources as they are."""
    return [unit for unit in units if (nearest := debug_link.nearest(unit)) and nearest[1]]


def by_unit(found: list[Function]) -> dict[str, list[Function]]:
    units = defaultdict(list)
    for one in found:
        units[unit_of(one)].append(one)
    return {unit: sorted(own, key=lambda one: (STATES.index(one.state), -one.form.more, one.title)) for unit, own in units.items()}


def line(one: Function) -> str:
    form = one.form
    doubt = "; but the prologue has the length of a constant, not of a local (homm4.sema.thumb)" \
        if form.rule.startswith("constant") and LOCAL.search(one.newest) and "constant" not in one.newest else ""
    other = "other parameters in 2002; " if form.other else ""
    calls = f"{form.calls[0]} calls" if form.calls[0] == form.calls[1] else f"{form.calls[0]} calls, there {form.calls[1]}"
    return (f"{form.file or form.unit + ', file not known'}; {form.size[0]:#x} bytes, there {form.size[1]:#x}; {calls}; {other}"
            f"{form.rule}{doubt}; {f'clue: {', '.join(form.clues)}; ' if form.clues else ''}unchanged in: {unchanged(form)}")


def show(units: list[str], clue: str | None) -> int:
    known = by_unit(collect(units or list(scan.units())))
    if clue:
        known = {unit: hits for unit, own in known.items() if (hits := [one for one in own if one.state in MEANING and clue in one.form.clues])}
        units = units or list(known)
    for unit in units or sorted(known, key=lambda unit: -sum(one.state not in (EQUAL, CHANGED, EXPLAINED) for one in known[unit])):
        own = known.get(unit, [])
        count = Counter(one.state for one in own)
        rest = sum(count[what] for what in MEANING)
        if units or rest:
            print(f"{unit}: {count[EQUAL]} equal to 2002, {count[CHANGED]} changed by Complete, {count[EXPLAINED]} explained, {rest} open")
        for one in own if units else ():
            if one.state in (*MEANING, CLASS):
                print(f"  {one.state:<6}{one.title}\n        {line(one)}\n        {one.newest or '-'}")
    print(f"[{sums(known)}]")
    if old := outdated(units or list(scan.units())):
        print(f"[older than their sources: the debug objects of {', '.join(old[:12])}{f' and {len(old) - 12} more' if len(old) > 12 else ''}. "
              "What changed since is not in the numbers; `homm4 debug-map UNIT...` compiles them]")
    return 0


def sums(known: dict[str, list[Function]]) -> str:
    count = Counter(one.state for own in known.values() for one in own)
    whole, rest = count.total(), sum(count[what] for what in MEANING)
    lines = sum(one.form.rule == "line" for own in known.values() for one in own)
    return (f"{whole - count[CLASS] - count[TABLE]:,} functions that 2002 has too: {count[EQUAL]:,} equal (in {lines} an assertion stands on another line), {count[CHANGED]:,} changed since, "
            f"{count[EXPLAINED]:,} explained by something of the debug build alone, {rest:,} open "
            f"({', '.join(f'{count[what]} {meaning}' for what, meaning in MEANING.items())}); "
            f"made by the compiler and otherwise: {count[CLASS]} for a class, {count[TABLE]} for a variable")


def cell(text: str) -> str:
    return text.replace("|", "\\|").replace("<", "&lt;")


def write() -> int:
    known, missing = by_unit(collect(list(scan.units()))), lacking()
    count = Counter(one.state for own in known.values() for one in own)
    rest = {unit: [one for one in own if one.state in MEANING] for unit, own in known.items()}
    rest = dict(sorted(((unit, own) for unit, own in rest.items() if own), key=lambda item: (-len(item[1]), item[0])))
    other = Counter(one.state for own in known.values() for one in own if one.form.other and not one.form.made)
    old = len(outdated(list(scan.units())))
    hits = Counter(clue for own in rest.values() for one in own for clue in one.form.clues)
    lines = [
        "<!-- Written by `homm4 sema open --write-readme`; do not edit. -->", "# Forms of 2002", "",
        "The debug build of 28 October 2002 survives as a linker map: the size of each function and the places of its calls. A function of ours "
        "that differs there has a form that the developers did not write, or Complete changed it. This page is the memory of that work: what "
        "is left, and what was compiled already with which result, so that nobody compiles the same form again. "
        "[How to read the map and which forms worked](../matching/README.md#forms-of-2002).", "",
        "The notes come from the ledger, `config/inlines/read/FILE.tsv`. Write one with "
        "`homm4 sema inlines --read --again --note 'tried DATE: the forms, with what each gave; untried: the next idea' FUNCTION`, "
        "and this page again with the command above. `homm4 sema open UNIT` shows one unit with its objects as they are.", "",
        "| Functions that 2002 has too | |", "| --- | ---: |",
        f"| equal to 2002: the size and every call | {count[EQUAL]:,} |",
        f"| changed by Complete: compiled without the change it was equal, or a release or a class proves it | {count[CHANGED]:,} |",
        f"| [explained](#explained): equal to 2002 with something of the debug build alone, so it is not in our source | {count[EXPLAINED]:,} |",
        *(f"| open: {meaning} | {count[what]:,} |" for what, meaning in MEANING.items()),
        f"| of those that Complete changed, 1.1 of July 2002 has the code to the byte: [doubt](#doubt-called-a-change-of-complete-but-11-has-the-code) "
        f"| {sum(doubtful(one) for own in known.values() for one in own):,} |",
        f"| of all these, with other parameters or another result in 2002: {other[EQUAL]} equal, {other[CHANGED]} changed by Complete, {other[EXPLAINED]} explained, "
        f"{sum(other[what] for what in MEANING)} open ({other[NEVER]} never looked at) | {other.total():,} |",
        f"| made by the compiler for a class that differs, [no reason written](#made-by-the-compiler) | {count[CLASS]:,} |",
        f"| initializers of variables that differ, most often tables with other entries; not looked at one by one | {count[TABLE]:,} |",
        f"| of 2002, not in our source, and not explained | {len(missing):,} |", "",
        f"{old} debug objects were older than their sources when this was written." if old else "All debug objects were made from the sources as they are.",
        "", "\"Unchanged in\" names the older programs that have the code of our text. The source of the debug build is that of the 1.x versions. So "
        "a function that stands in 1.0 of March or in 1.1 of July 2002 has not changed, and its difference is ours to find. If only 2.2 of "
        "October 2002 has it, the add-on can have changed it. \"offsets\": the same instructions, but a class has grown. \"perhaps\": the same "
        "code, but so short that it can be another function. \"no address\": Complete has no code of its own for it.", "",
        "A clue is a length that had one cause wherever somebody found it; `homm4 sema open --clue NAME` lists its functions:", "",
        "| Clue | What to try first | Open functions |", "| --- | --- | ---: |",
        *(f"| {name} | {text} | {hits[name]} |" for name, text in clues.TEXT.items()), "",
        "| Unit | Equal | Changed by Complete | Open | Ideas | Never | Tried |", "| --- | ---: | ---: | ---: | ---: | ---: | ---: |"]
    for unit, own in rest.items():
        here = Counter(one.state for one in known[unit])
        lines.append(f"| [{unit}](#{unit}) | {here[EQUAL]} | {here[CHANGED]} | {len(own)} | {here[IDEAS]} | {here[NEVER]} | {here[TRIED]} |")
    if missing:
        lines += ["", "## Functions that we lack", "", *(f"- `{name}` in {unit}: {cell(reason)}" for unit, name, reason in missing)]
    for unit, own in rest.items():
        lines += ["", f"## {unit}", ""]
        for one in own:
            lines += [f"- **{one.state}** `{one.title}`<br>{cell(line(one))}" + (f"<br>{cell(one.newest)}" if one.newest not in ("", "-") else "")]
    if traces := sorted((one for own in known.values() for one in own if one.state == EXPLAINED), key=lambda one: (unit_of(one), one.title)):
        lines += ["", "## Explained", "", "The debug build has a call, a block or a version of its own that the releases before and after it do not have, or a "
                  "word that no program shows. We know the length and the place, not what it said, so it is not in our source.", "",
                  *(f"- `{one.title}` ({unit_of(one)}): {cell(one.newest.removeprefix(f'{EXPLAINED}: '))}" for one in traces)]
    if doubt := sorted((one for own in known.values() for one in own if doubtful(one)), key=lambda one: (unit_of(one), one.title)):
        lines += ["", "## Doubt: called a change of Complete, but 1.1 has the code", "",
                  f"In {len(doubt)} of the {count[CHANGED]:,} functions that Complete changed by their notes, the program of July 2002 has Complete's code to the byte. "
                  "So the release did not change. Either the difference leaves no trace in a release, as an assertion or a test that the call makes "
                  "itself, or the branch of 2002 changed the function and Complete does not descend from that, or the form is ours to find.", "",
                  *(f"- `{one.title}` ({unit_of(one)}): {cell(one.newest)}" for one in doubt)]
    if made := sorted((one for own in known.values() for one in own if one.state == CLASS), key=lambda one: one.title):
        lines += ["", "## Made by the compiler", "", "Destructors, copies and `=` have no text. A member or a base that Complete has more, or fewer, "
                  "changes them; the reason goes into `config/reviews/debug_map.tsv`, cause `calls` or `size`.", "",
                  "| Function | Unit | Calls | There | Bytes | There |", "| --- | --- | ---: | ---: | ---: | ---: |",
                  *(f"| `{one.title}` | {one.form.unit} | {one.form.calls[0]} | {one.form.calls[1]} | {one.form.size[0]} | {one.form.size[1]} |"
                    for one in made)]
    changed = tsv.write_if_changed(PAGE, ("\n".join(lines) + "\n").encode())
    print(f"[open] {PAGE.relative_to(ROOT)} {'written' if changed else 'is up to date'}: {sums(known)}")
    return 0


def run(args: argparse.Namespace) -> int:
    if strangers := [unit for unit in args.unit if unit not in scan.units()]:
        die(f"config/units.toml has no unit {', '.join(strangers)}")
    return write() if args.write_readme else show(args.unit, args.clue)


def options(parser: argparse.ArgumentParser) -> None:
    parser.set_defaults(run=run)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--clue", choices=list(clues.TEXT), help="only the open functions with this clue")
    parser.add_argument("--write-readme", action="store_true", help="write docs/todos/debug-forms.md")
