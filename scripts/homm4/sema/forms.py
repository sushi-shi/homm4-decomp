"""homm4 sema forms - many forms of one function in one compile, against the debug build of 2002 and then against Complete.

    homm4 sema forms FUNCTION                 prints the definition, as the first form of a file
    homm4 sema forms FUNCTION --climb         looks for the form of 2002 by itself: homm4.sema.climb
    homm4 sema forms FUNCTION FILE            tries every form in the file. In front of each stands a line `//// NAME`; a form is a
                                              whole definition of the function, with its own name
    homm4 sema forms FUNCTION --behind FILE --as NAME
                                              for a constructor or a destructor of a class that Complete changed: FILE is put behind the
                                              source of the unit and holds a class of its own, with the bases and members of 2002; its
                                              function whose name contains NAME is compared with what 2002 has for FUNCTION

    FILE                                 the source of the unit                    build/forms/UNIT.obj
    //// now                             int t_x::f(int a) const { ... }           ?f@t_x@@   as it is
    int t_x::f(int a) const { ... }  --> int t_x::f__1(int a) const { ... }  -->   ?f__1@t_x@@  size, calls --> symbols/shapes.tsv
    //// the loop from the back          int t_x::f__2(int a) const { ... }        ?f__2@t_x@@
    int t_x::f(int a) const { ... }

The copies stand behind the function with its line numbers, for the assertions, and the class gets a declaration of each. A form may have
the result and the parameters of 2002 instead of Complete's; then it is compared with 2002 alone. Hundreds of forms take as long as one.
A constructor, a destructor, an operator, a template or a function in a header cannot be copied so, nor a virtual function that replaces
one of a second base, whose `this` a copy does not have: there each form is a compile of its own.

A form that is equal to 2002 is then put in place of the function, and the unit is compiled as for Complete: "exact" if no function of the
unit loses its code. For a function that Complete copies into its callers these decide. Nothing in src/ and include/ changes, but nothing else
may compile in this checkout meanwhile. The result belongs into the ledger, also when no form fits: `homm4 sema open`.
"""
from __future__ import annotations

import argparse
import re
from collections.abc import Callable, Sequence
from dataclasses import dataclass, replace
from pathlib import Path

from homm4.build import build
from homm4.cleanliness import scan
from homm4.compare import normalize
from homm4.compile import cc
from homm4.core import coff, wine
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources
from homm4.model import plain
from homm4.sema import climb, inlines, shape
from homm4.sema.function import die

FOLDER = ROOT / "build/forms"
HEADING = re.compile(r"^////[ \t]*(.*)\n", re.M)
#: So many forms that are equal to 2002 are compiled for Complete.
JUDGED = 12


@dataclass(frozen=True, slots=True)
class Target:
    """The function that the forms stand for."""
    unit: str
    path: Path
    title: str
    class_: str             # "" for a free function
    word: str               # its name without the class
    first: int              # the lines of its definition
    last: int
    copyable: bool

    @property
    def text(self) -> str:
        return "".join(self.path.read_text("latin-1").splitlines(keepends=True)[self.first - 1:self.last])


def target(selector: str) -> Target:
    found = [(file, one) for file, functions in inlines.functions_named(selector) for one in functions]
    if len(found) != 1:
        die(f"{selector}: " + ("no function with a body has this name" if not found else
                               "name one of\n" + "\n".join(f"  '{one['title']}'" for _, one in found)))
    file, one = found[0]
    path = ROOT / one["file"]
    name = one["name"].rpartition("::")[2]
    copyable = path.suffix == ".cpp" and one["kind"] != "template" and not one["special"] and not one["inline"] and name.isidentifier()
    return Target(inlines.owner()[file], path, one["title"], one["class"].rpartition("::")[2], name, one["line"], one["end"], copyable)


def forms(path: Path) -> dict[str, str]:
    """Name -> definition."""
    parts = HEADING.split(path.read_text("latin-1"))
    if parts[0].strip() or len(parts) < 3:
        die(f"{path}: a form begins with a line `//// NAME`")
    found = {name.strip() or f"form {number}": text.strip("\n") + "\n" for number, (name, text) in enumerate(zip(parts[1::2], parts[2::2]), 1)}
    if len(found) < len(parts) // 2:
        die(f"{path}: two forms have the same name")
    return found


def renamed(text: str, word: str, number: int) -> str:
    """The definition or declaration under the name of a copy."""
    # A type in front of the definition may have a member with the same name: its lines are indented.
    start = re.search(rf"(?m)^[^\s#/}}].*(?<![\w~]){re.escape(word)}\s*\(", text)
    at = start.start() if start else 0
    new, count = re.subn(rf"(?<![\w~]){re.escape(word)}(?=\s*\()", f"{word}__{number}", text[at:], count=1)
    return text[:at] + new if count else die(f"form {number} is no definition of {word}")


def declared(one: Target) -> tuple[Path, int, str]:
    """The file with the class, the place behind the declaration of the function, and the declaration."""
    for path in (one.path, *scan.closure(one.path)):
        text = scan.texts()[path]
        for match in re.finditer(rf"\b(?:class|struct)\s+(?:\w+::)*{re.escape(one.class_)}\b[^;{{}}()]*\{{", text):
            depth, end = 1, match.end()
            while depth and end < len(text):
                depth += (text[end] == "{") - (text[end] == "}")
                end += 1
            fitting = [found for found in re.finditer(rf"[^;{{}}:]*(?<![\w~]){re.escape(one.word)}\s*\([^;{{}}]*;", text[match.end():end])]
            fitting = same(one, fitting, lambda found: found[0])
            if len(fitting) == 1:
                begin, last = match.end() + fitting[0].start(), match.end() + fitting[0].end()
                if "//" in text[text.rfind("\n", 0, begin) + 1:begin]:  # behind the colon of a comment
                    begin = text.index("\n", begin)
                return path, last, text[begin:last]
    return die(f"{one.title}: its declaration was not found")


def parameters(signature: str) -> list[list[str]]:
    """The words of each parameter, without those that two spellers put in another order: `const t_x &`, `t_x const& name`."""
    inner = signature[signature.find("(") + 1:signature.rfind(")")]
    depth, found = 0, [""]
    for one in inner:
        depth += (one in "<(") - (one in ">)")
        found = [*found, ""] if one == "," and not depth else [*found[:-1], found[-1] + one]
    words = [re.findall(r"\w+|[*&<>]", re.sub(r"\b(?:const|class|struct|enum|std)\b", "", text.partition("=")[0])) for text in found]
    return [] if words in ([[]], [["void"]]) else words


def same[T](one: Target, found: list[T], signature: Callable[[T], str]) -> list[T]:
    """Of several functions with the name those with its parameters; else those with as many; else all."""
    own = parameters(one.title)
    many = [each for each in found if len(parameters(signature(each))) == len(own)]
    return [each for each in many if all(there[:len(here)] == here and len(there) <= len(here) + 1
                                         for here, there in zip(own, parameters(signature(each))))] or many or found


def head(one: Target, text: str) -> str:
    """What stands in front of the body, on one line; a form may have includes, declarations and types in front of it."""
    start = re.search(rf"(?m)^[^\s#/}}].*(?<![\w~]){re.escape(one.word)}\s*\(", text)
    text = text[start.start():] if start else text
    front = re.split(r"\{|\)\s*:(?!:)", text, maxsplit=1)
    return " ".join((front[0] + (")" if text[len(front[0])] == ")" else "")).split())


def other_head(one: Target, text: str) -> bool:
    """Whether a form has another result or other parameters than the function has: 2002 had them, and Complete's callers do not fit it."""
    ours, form = (re.sub(r"(?<=[\w&*>])\s+\w+(?=\s*[,)])", "", head(one, each)) for each in (one.text, text))
    return ours != form


def with_copies(one: Target, texts: list[str], numbers: Sequence[int] = ()) -> dict[str, str]:
    """File name -> its text with a copy of the function for each form. `numbers`: the first line of each, if it is not that of the function."""
    lines = one.path.read_text("latin-1").splitlines(keepends=True)
    copies = [f"#line {line}\n{renamed(re.sub(r'^static\s+', '', text), one.word, number)}"
              for number, (text, line) in enumerate(zip(texts, numbers or [one.first] * len(texts)), 1)]
    changed = {one.path: "".join([*lines[:one.last], *copies, f"#line {one.last + 1}\n", *lines[one.last:]])}
    if one.class_:
        path, at, text = declared(one)
        # Without its comments, which may stand in front of it, and without `virtual`: a copy has no place in the table.
        text = re.sub(r"\bvirtual\s+", "", re.sub(r"//[^\n]*\n|^\s*\w+\(0x\w+[^)]*\)", "\n", text)).strip()
        static = "static " if re.search(r"\bstatic\b", text) else ""
        own = [f"{static}{head(one, form).replace(f'{one.class_}::{one.word}', one.word, 1)};" if other_head(one, form) else text for form in texts]
        more = "\n" + "\n".join(renamed(each, one.word, number) for number, each in enumerate(own, 1)) + "\n#line {}\n"
        source = changed.get(path) or path.read_text("latin-1")
        more = more.format(source[:at].count("\n") + 1)
        changed[path] = source[:at] + more + source[at:]
    return {path.name: text for path, text in changed.items()}


def in_place(one: Target, text: str) -> dict[str, str]:
    lines = one.path.read_text("latin-1").splitlines(keepends=True)
    return {one.path.name: "".join([*lines[:one.first - 1], text, f"#line {one.last + 1}\n", *lines[one.last:]])}


def compiled(unit: str, texts: dict[str, str], debug: bool, names: bool = False, all_errors: bool = False) -> coff.Coff | str:
    """The object of a unit with these texts in place of its files, or what the compiler says. `names`: with those of the locals."""
    files, out = FOLDER / "files", FOLDER / f"{unit}{'-names' if names else ''}.obj"
    files.mkdir(parents=True, exist_ok=True)
    for name, text in texts.items():
        (files / name).write_text(text, "latin-1")
        wine.INSTEAD[name] = str(files / name)
    try:
        cc.compile_to(out, unit, ["/Z7" if names and flag == "/Zd" else flag for flag in cc.flags_of(unit, debug)])
    except SystemExit as error:
        return str(error) if all_errors else "\n".join([line for line in str(error).splitlines() if "error" in line][:4] or [str(error)[:300]])
    finally:
        wine.INSTEAD.clear()
        wine.gather()
    return coff.Coff.read(out)


def of_2002(one: Target, names: list[str]) -> tuple[str, shape.Shape]:
    """The decorated name of the function and what 2002 says of it."""
    units, common = shape.debug_shapes()
    theirs = units.get(shape.original(one.unit), {})
    own = [name for name in names if (scoped := shape.scoped(name)) and re.match(rf"\?{one.word}@{one.class_ + '@' if one.class_ else ''}", scoped)
           or one.word in ("operator", one.class_) or one.word.startswith(("~", "operator"))]
    other = shape.retyped([name for name in names if plain(name) not in common], theirs, {plain(name) for name in names})
    fitting = [(name, found) for name in own if (found := theirs.get(plain(name)) or common.get(plain(name)) or other.get(plain(name)))]
    if len(fitting) > 1:
        short = shape.undecorated([name for name, _ in fitting])
        fitting = same(one, [(name, found) for name, found in fitting if inlines.without_arguments(shape.short(short[name])).endswith(
            f"{one.class_}::{one.word}" if one.class_ else one.word)], lambda each: short[each[0]])
    return fitting[0] if len(fitting) == 1 else die(f"{one.title}: 2002 has {len(fitting)} functions that it can be")


def verdict(one: Target, ours: shape.Compiled, there: shape.Shape) -> str:
    """"" if the size and the calls are those of 2002, else each place with the bytes that 2002 has more or fewer."""
    row = shape.Row(one.unit, ours, there)
    if row.verdict == shape.EQUAL:
        return ""
    places = [f"{part.more:+d} to {', '.join(re.split('@', name)[0].lstrip('?') or 'the end' for _, name in part.here)}"
              + (f" ({len(part.there) - len(part.here):+d} calls)" if len(part.there) != len(part.here) else "") for part in shape.apart(row)]
    return f"{sum(part.more for part in shape.apart(row)):+d}: " + "; ".join(places[:8]) + (f"; {len(places) - 8} more" if len(places) > 8 else "")


def against_2002(one: Target, texts: dict[str, str]) -> dict[str, str]:
    """Form -> its verdict."""
    result = {}
    if one.copyable:
        object_ = compiled(one.unit, with_copies(one, [*texts.values(), one.text]), True)
        if isinstance(object_, str):
            die(object_)
        found = {function.name: function for function in shape.compiled(object_)}
        name, there = of_2002(one, [name for name in found if f"{one.word}__" not in name])
        copies = {int(match[1]): function for key, function in found.items() if (match := re.search(rf"\b{one.word}__(\d+)@", key))}
        own = copies[len(texts) + 1]
        if (own.size, [at for at, _ in own.calls]) == (found[name].size, [at for at, _ in found[name].calls]):
            return {form: verdict(one, replace(copies[number], name=name), there) if number in copies else "no code"
                    for number, form in enumerate(texts, 1)}
    for form, text in texts.items():
        object_ = compiled(one.unit, in_place(one, text), True)
        if isinstance(object_, str):
            result[form] = object_
            continue
        found = {function.name: function for function in shape.compiled(object_)}
        name, there = of_2002(one, list(found))
        result[form] = verdict(one, found[name], there)
    return result


def exact(unit: str, object_: coff.Coff) -> dict[str, bool]:
    """The functions of the unit in Complete, and whether this object has their code."""
    def bodies(side: coff.Coff) -> dict[str, tuple]:
        return {symbol.name: (section.data, [(fixup.offset, fixup.kind, fixup.symbol.name) for fixup in section.relocations])
                for symbol in side.symbols if symbol.section > 0 and (section := side.sections[symbol.section - 1])}

    comparison = normalize.of(unit, Pe(VIEW), object_)
    ours, theirs = map(bodies, comparison.objects())
    return {(name := comparison.title(rva)): ours.get(name) == theirs[name] for rva in comparison.theirs}


def against_complete(one: Target, texts: dict[str, str]) -> None:
    build.make([one.unit])  # the names of the addresses are those of the source as it is now
    now = compiled(one.unit, {}, False)
    if isinstance(now, str):
        die(now)
    before = exact(one.unit, now)
    if other := [name for name, same_code in before.items() if not same_code and re.match(rf"\?{one.word}@", name)]:
        print(f"  {', '.join(other)}: not exact as it is now, so no form can be judged")
        return
    for form, text in texts.items():
        object_ = compiled(one.unit, in_place(one, text), False)
        if isinstance(object_, str):
            print(f"  {form}: {object_}")
            continue
        after = exact(one.unit, object_)
        fell, rose = ([name for name in before if before[name] == was and after.get(name, False) != was] for was in (True, False))
        print(f"  {form}: " + ("exact" if not fell else f"{len(fell)} functions lose their code: {', '.join(fell[:4])}")
              + (f"; {len(rose)} gain it: {', '.join(rose[:4])}" if rose else ""), flush=True)


def behind(one: Target, file: Path, stand_in: str) -> str:
    """The verdict for the function of the text in `file`, compiled behind the unit's source, whose name contains `stand_in`."""
    source = sources()[one.unit].path
    object_ = compiled(one.unit, {source.name: source.read_text("latin-1") + "\n" + file.read_text("latin-1")}, True)
    if isinstance(object_, str):
        die(object_)
    found = {function.name: function for function in shape.compiled(object_)}
    short = shape.undecorated(list(found))
    ours = [function for name, function in found.items() if stand_in in name or stand_in in shape.short(short.get(name, name))]
    if len(ours) != 1:
        die(f"{file}: {len(ours)} functions have {stand_in} in their name" + "".join(
            f"\n    {shape.short(short.get(each.name, each.name))}" for each in ours[:8]))
    name, there = of_2002(one, [name for name in found if name != ours[0].name])
    return verdict(one, replace(ours[0], name=name), there)


def run(args: argparse.Namespace) -> int:
    one = target(args.function)
    if args.behind:
        if not args.stand_in:
            die("--behind needs --as NAME, a part of the name of the function that stands for this one")
        said = behind(one, Path(args.behind), args.stand_in)
        print(f"  {args.stand_in}: {said or 'equal to 2002'}")
        print(f"[{one.title}: the function behind the source is {'equal to' if not said else 'not'} 2002]")
        return 0
    if args.climb:
        texts = climb.climb(one, args.rounds, args.width)
        if not texts:
            print(f"[{one.title}: no form is equal to 2002]")
            return 0
        # In the place of the function, where it will stand.
        one = replace(one, copyable=False)
        texts = dict(list(texts.items())[:JUDGED])
        result = against_2002(one, texts)
        found = ROOT / f"build/forms/{re.sub(r'\W+', '_', one.title)[:60]}.forms"
        found.write_text("".join(f"//// {name}\n{text}" for name, text in texts.items()), "latin-1")
        print(f"[{one.title}: {sum(not verdict for verdict in result.values())} forms are equal to 2002, now in {found.relative_to(ROOT)}]")
        against_complete(one, {name: text for name, text in texts.items() if not result[name]})
        return 0
    if args.file is None:
        print(f"//// now\n{one.text}", end="")
        return 0
    texts = forms(Path(args.file))
    result = against_2002(one, texts)
    for form in sorted(result, key=lambda form: (len(result[form]) > 0, result[form].count(";"), len(result[form]))):
        print(f"  {form}: {result[form] or 'equal to 2002'}")
    equal = {form: texts[form] for form, text in result.items() if not text}
    print(f"[{one.title}: {len(equal)} of {len(texts)} forms are equal to 2002]")
    equal = {form: text for form, text in equal.items() if not other_head(one, text)}
    if equal and not args.debug_only:
        print(f"The unit in Complete with each of them{f' (the first {JUDGED})' if len(equal) > JUDGED else ''}:")
        against_complete(one, dict(list(equal.items())[:JUDGED]))
    return 0


def options(parser: argparse.ArgumentParser) -> None:
    parser.set_defaults(run=run)
    parser.add_argument("function")
    parser.add_argument("file", nargs="?")
    parser.add_argument("--debug-only", action="store_true", help="2002 alone")
    parser.add_argument("--behind", metavar="FILE", help="a text for behind the unit's source, with a class of its own in 2002's shape")
    parser.add_argument("--as", dest="stand_in", metavar="NAME", help="with --behind: a part of the name of the function there")
    parser.add_argument("--climb", action="store_true", help="look for the form: single changes of the function, and joins of them")
    parser.add_argument("--rounds", type=int, default=3, help="of --climb, each from the nearest forms of the one before")
    parser.add_argument("--width", type=int, default=4, help="so many forms go into the next round")
