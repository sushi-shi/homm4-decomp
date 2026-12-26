"""homm4.sema.shape - our source against the debug build of October 2002.

Of that build only the linker map exists: the size of each function and the offsets of its calls
(config/symbols/shapes.tsv). Without optimization every statement keeps its own code, so a function of
the same size with its calls at the same offsets very likely has the original statements.

    build/debug/<unit>.obj + symbols/shapes.tsv  -->  text

It is evidence only: it writes no table, and no score and no ledger depends on it.
"""
from __future__ import annotations

import argparse
import difflib
import re
from collections import Counter, defaultdict
from collections.abc import Sequence
from dataclasses import dataclass, replace
from functools import cache
from itertools import accumulate
from pathlib import Path

from homm4.build import build, configure, debug_link
from homm4.compile import cc
from homm4.core import coff, tables
from homm4.core.project import ROOT, sources
from homm4.core.tables import Shape
from homm4.model import plain
from homm4.sema import thumb
from homm4.sema.brief import short, undecorated
from homm4.sema.function import Index, SourceMap, die, selects, source_map

EQUAL, SIZE, CALLS, UNUSED, NEW, ABSENT = VERDICTS = (
    "equal", "size differs", "calls differ", "not used there", "not in the debug map", "not in our source")
#: Said of the two initializers of <locale>'s statics in a unit whose debug object lacks them.
HEADER = "precompiled.h came after the debug build"
OTHER = "other parameters there"
#: So many lines at most does Complete have in front of an assertion that stood before line 128 in 2002.
FEW = 32
#: A function of a class or of its own, constructors too: not the templates, whose arguments are a part of the name.
SCOPED = re.compile(r"\?(?:\?[01])?[a-z_]\w*@(?:[\w%:.\\?]+@)*@", re.I)


@dataclass(frozen=True, slots=True)
class Compiled:
    """A function of our debug object."""
    name: str
    kind: str
    size: int
    calls: tuple[tuple[int, str], ...]      # offset of the relative field, the name it refers to
    lines: tuple[tuple[int, int], ...] = () # offset of the call of an assertion, the line it hands over

    def renumbers(self, at: int, more: int) -> bool:
        """Whether the line of the assertion at `at` can make it `more` bytes longer in 2002: the push of a number
        above 127 takes 3 bytes more. The sources of 2002 are those of today but for some lines: 540 was never below 128."""
        line = dict(self.lines).get(at)
        return line is not None and (more == 3 and line < 128 or more == -3 and 128 <= line < 128 + FEW)


@dataclass(frozen=True, slots=True)
class Row:
    """One function of a unit: at least one side is there."""
    unit: str
    ours: Compiled | None
    debug: Shape | None
    note: str = ""
    used: bool = True       # by the unit's object of the debug build

    @property
    def name(self) -> str:
        return (self.ours or self.debug).name

    @property
    def verdict(self) -> str:
        if self.debug is None:
            return NEW
        if self.ours is None:
            return ABSENT
        ours = renumbered(self.ours, self.debug)
        if ours.size not in self.debug.sizes:
            return SIZE
        if tuple(at for at, _ in ours.calls) != self.debug.calls:
            return CALLS
        return EQUAL if self.used else UNUSED

    def text(self) -> str:
        ours = f"{self.ours.size:#x}" if self.ours else "-"
        return f"  {self.verdict:<21}{ours:>7}{room(self.debug) if self.debug else '-':>14}  {self.name}{self.note}"


def renumbered(ours: Compiled, debug: Shape) -> Compiled:
    """Ours with the line numbers of the debug build, as far as they show: an `assert` hands over its line,
    and the push of a number above 127 takes 3 bytes more."""
    if len(ours.calls) != len(debug.calls):
        return ours
    moved, shift = [], 0
    for (at, name), there in zip(ours.calls, debug.calls):
        if ours.renumbers(at, there - at - shift):
            shift = there - at
        moved.append((at + shift, name))
    return replace(ours, size=ours.size + shift, calls=tuple(moved))


def room(shape: Shape) -> str:
    """The size, or the sizes it can have where the linker filled up behind the function."""
    low, high = shape.sizes[0], shape.sizes[-1]
    return f"{high:#x}" if low == high else f"{max(low, 1):#x}-{high:#x}"


def compiled(object_: coff.Coff) -> list[Compiled]:
    """The functions of an object, in its order."""
    found, inside = [], defaultdict(list)
    for symbol in object_.symbols:          # once for all: a debug object has a section for each of its thousand functions
        inside[symbol.section].append(symbol)
    for number, section in enumerate(object_.sections, 1):
        if section.name != ".text":
            continue                        # .text$x holds the exception funclets
        own = next(s for s in inside[number] if s.name == section.name and s.aux)
        any_copy = section.flags & coff.COMDAT and own.aux[14] == 2         # IMAGE_COMDAT_SELECT_ANY
        symbols = sorted((s for s in inside[number] if s.type == coff.FUNCTION_TYPE and s.storage in (coff.EXTERNAL, coff.STATIC, coff.LABEL)
                          and s.name != section.name), key=lambda s: s.value)
        for symbol, end in zip(symbols, [*(s.value for s in symbols[1:]), section.size]):
            kind = ("inline" if any_copy else "init" if symbol.name.startswith("_$E")
                    else "static" if symbol.storage == coff.STATIC else "ordinary")
            found.append(Compiled(symbol.name, kind, end - symbol.value, tuple(sorted(
                (fixup.offset - symbol.value, fixup.symbol.name) for fixup in section.relocations
                if fixup.kind == coff.REL32 and symbol.value <= fixup.offset < end)), tuple(
                    (fixup.offset - symbol.value, pushed_line(section.data, fixup.offset)) for fixup in section.relocations
                    if fixup.symbol.name == "__assert" and symbol.value <= fixup.offset < end)))
    return found


def pushed_line(code: bytes, call: int) -> int:
    """The line that the assertion whose call has its field at `call` hands over, in front of two pushes of an address."""
    push = call - 1 - 10
    return code[push - 1] if code[push - 2] == 0x6A else int.from_bytes(code[push - 4:push], "little")


@cache
def debug_shapes() -> tuple[dict[str, dict[str, Shape]], dict[str, Shape]]:
    """The functions of each object of the debug map, and those of all that other units can call, by plain name."""
    units, common = {}, {}
    for shape in tables.shapes():
        units.setdefault(shape.unit, {})[plain(shape.name)] = shape
        if shape.kind in ("ordinary", "inline"):
            common[plain(shape.name)] = shape
    return units, common


def original(unit: str) -> str:
    """The name of its object in the debug build: that of our source file. config/units.toml has some names off by one unit."""
    return sources()[unit].path.stem


def object_of(unit: str) -> coff.Coff:
    """The debug object of this checkout, or that of the main branch where it fits our sources better."""
    path, _ = debug_link.nearest(unit) or die(f"{unit} has no debug object: homm4 sema shape {unit}")
    return coff.Coff.read(path)


def make(units: list[str]) -> None:
    """Compile what is not up to date."""
    if units:
        build.ninja(configure.configure(units), [str((cc.DEBUG / f"{unit}.obj").relative_to(ROOT)) for unit in units])


def scoped(name: str) -> str | None:
    """The name of a function with its class, without its parameters: `?f@c@@QAEXH@Z` -> `?f@c@@`. None for what the compiler makes."""
    found = SCOPED.match(plain(name))
    return found[0] if found else None


def parameters(names: list[str]) -> dict[str, list[str]]:
    """Decorated name -> the types of its parameters, and its constness."""
    found = {}
    for name, text in undecorated(names).items():
        inner, _, behind = text.partition("(")[2].rpartition(")")
        depth, types = 0, [""]
        for one in inner:
            depth += (one in "<(") - (one in ">)")
            if one == "," and not depth:
                types.append("")
            else:
                types[-1] += one
        found[name] = [*(kind.strip() for kind in types), behind.strip()]
    return found


#: The room of a parameter that is no pointer, no reference and not 4 bytes.
ROOM = {"double": 8, "__int64": 8, "struct t_screen_point": 8, "struct t_map_point_2d": 8, "struct t_level_map_point_2d": 12, "struct t_adv_map_point": 12}


def new_parameters(rows: list[Row]) -> dict[str, set[int]]:
    """Name of a function that has other parameters in 2002 -> the places from EBP of those that only ours has."""
    types, found = parameters([name for row in rows for name in (plain(row.ours.name), row.debug.name)]), {}
    for row in rows:
        there, at = Counter(types[row.debug.name][:-1]), 8
        found[row.name] = own = set()
        for kind in types[plain(row.ours.name)][:-1]:
            if there[kind]:
                there[kind] -= 1
            else:
                own.add(at)
            at += 4 if kind.endswith(("*", "&")) else ROOM.get(kind, 4)
    return found


def same_instance(ours: list[str], theirs: list[str]) -> bool:
    """An inline function outside of a class is a template, of which the name keeps no arguments: `bound_handler(t_scanner&, ...)` and
    `bound_handler(t_subject&, ...)` are two functions. One is `get_bitset<248>` and `<232>`, or a class that was not in a file's own namespace."""
    one, other = ([re.sub(r"\?\w+::|\d+", "", kind) for kind in types] for types in (ours, theirs))
    return one == other


def retyped(ours: list[str], theirs: dict[str, Shape], names: set[str]) -> dict[str, Shape]:
    """The functions of ours whose parameters or result changed after 2002: one of the name is left over here, and one there. If there are
    several, those with the most types in common belong together: check_level(map, window, frame, player) to check_level(map, window, player)."""
    here, there = defaultdict(list), defaultdict(list)
    for name in ours:
        here[scoped(name)].append(plain(name))
    for name, shape in theirs.items():
        if name not in names:
            there[scoped(name)].append(shape)
    both = {}
    for name in filter(there.get, filter(None, here)):
        found, shapes = here[name], {shape.name: shape for shape in there[name]}
        # Of several, neither a template of the library nor the code that the compiler makes for a second base (`$4`, W, O, G) tells its own.
        if len(found) == len(shapes) == 1 or not (name.endswith("@std@@") or found[0].startswith(("$4", "W", "O", "G"), len(name))):
            both[name] = found, shapes
    types = parameters([one for sides in both.values() for side in sides for one in side])

    def likeness(pair: tuple[str, str]) -> tuple[int, int]:
        ours, theirs = (types[one] for one in pair)
        return sum(block.size for block in difflib.SequenceMatcher(None, ours, theirs, autojunk=False).get_matching_blocks()), -abs(len(ours) - len(theirs))

    pairs = {}
    for name, (found, shapes) in both.items():
        template = any(shape.kind == "inline" and shape.name.startswith("Y", len(name)) for shape in shapes.values())
        choice = [(mine, other) for mine in found for other in shapes if not template or same_instance(types[mine], types[other])]
        for mine, other in sorted(choice, key=likeness, reverse=True):
            if mine not in pairs and other in shapes:
                pairs[mine] = shapes.pop(other)
    return pairs


@cache
def rows(unit: str, object_: coff.Coff | None = None) -> list[Row]:
    """Every function of our object in its order, then what only the map's object has."""
    order = {name: at for at, (name, _, _) in enumerate(tables.debug_units())}
    units, common = debug_shapes()
    there = original(unit)
    theirs, ours = units.get(there, {}), compiled(object_ or object_of(unit))
    # The compiler numbers initializers from a counter that every header moves. So the n-th of ours is the
    # n-th of the map, if there are as many.
    init = [one.name for one in ours if one.kind == "init"]
    later = set() if any(name == there and ends for name, _, ends in tables.debug_units()) else set(init[-2:])
    init = [name for name in init if name not in later]
    debug_init = [shape for shape in theirs.values() if shape.kind == "init"]
    pairs = dict(zip(init, debug_init)) if len(init) == len(debug_init) else {}
    changed = retyped([one.name for one in ours if plain(one.name) not in common], theirs, {plain(one.name) for one in ours})
    found, paired = [], set()
    for one in ours:
        name = plain(one.name)
        shape = pairs.get(one.name) if one.kind == "init" else theirs.get(name) or common.get(name) or changed.get(name)
        notes, used = [HEADER] if one.name in later else [], True
        if shape is not None:
            if name in changed:
                notes.append(OTHER)
            paired.add(shape)
            if shape.kind != one.kind:
                notes.append(f"{one.kind} here, {shape.kind} there")
            if one.kind == "init" and shape.name != one.name:
                notes.append(f"{shape.name} there")
            if shape.kind == "ordinary" and shape.unit != there:
                notes.append(f"in {shape.unit} there")
            elif order.get(shape.unit, len(order)) > order.get(there, len(order)):
                # Without optimization an object holds each inline function it uses, and the linker keeps the first.
                used = False
                notes.append(f"{shape.unit} is the first object that holds it")
        found.append(Row(unit, one, shape, f"  [{'; '.join(notes)}]" if notes else "", used))
    return found + [Row(unit, None, shape) for shape in theirs.values() if shape not in paired]


def counts(found: list[Row]) -> str:
    number = Counter(row.verdict for row in found)
    return ", ".join(f"{number[verdict]} {verdict}" for verdict in VERDICTS if number[verdict])


def everything(units: list[str]) -> list[Row]:
    """The differences of each unit; an inline function that several hold counts once."""
    found = {}
    for unit in units:
        own = rows(unit)
        print(f"[{unit}: {counts(own)}]")
        for row in own:
            if (row.verdict != EQUAL or row.note) and HEADER not in row.note:
                print(row.text())
            scope = unit if row.ours is None or row.ours.kind in ("static", "init") else "-"
            found[scope, plain(row.name), row.verdict] = row
    return list(found.values())


def mention(names: list[str]) -> list[str]:
    """The units with source that may hold one of these functions: its name, or that of its class or
    namespace, stands in the unit's text or in a header it reaches."""
    words = set()
    for name in names:
        words |= set(re.match(r"\??(?:\?_?.)?(?:\?\$)?(\w*)@?(?:\?\$)?(\w*)", name).groups()) - {""}
    pattern, texts = re.compile(rf"\b(?:{'|'.join(sorted(words))})\b"), {}

    def has(path: Path) -> bool:
        if path not in texts:
            texts[path] = bool(pattern.search(path.read_text("latin-1")))
        return texts[path]

    return [unit for unit, source in sources().items() if any(map(has, [source.path, *cc.headers(source.path)]))]


def functions(selector: str) -> list[Row]:
    """The functions of the debug map that a selector means, each from the first unit with source that holds it."""
    if re.fullmatch(r"(?:0x|fn_)[0-9a-fA-F]+", selector):
        index = Index()
        rva = index.rva(selector)
        selector = index.title(rva)
        if selector.startswith("_$E"):
            die(f"{selector} is an initializer, numbered anew in each unit: homm4 sema shape {tables.unit_of(rva)}")
    meant = selects(plain(selector))
    open_ = [shape for shape in tables.shapes() if meant(plain(shape.name))]
    if not open_:
        die(f"{selector}: no function of the debug map and no unit of config/units.toml has this name")
    found = []

    def search(units: list[str]) -> None:
        make(units)
        for unit in units:
            for row in rows(unit):
                if row.ours and row.debug in open_:
                    open_.remove(row.debug)
                    found.append(row)

    search([unit for unit in sources() if any(original(unit) == shape.unit for shape in open_)])
    if open_:
        search(mention([shape.name for shape in open_]))
    # A template has an instance for each type, most with the same shape: one line for them.
    alike = {}
    for shape in open_:
        alike.setdefault((shape.kind, shape.sizes, shape.calls), []).append(shape)
    return found + [Row(first.unit, None, first, f"  [and {len(more)} of the same shape]" if more else "")
                    for first, *more in alike.values()]


def helpers(unit: str) -> bool:
    """The inline functions by which our unit and the map's differ, and where the calls can be missing.

    An object of the debug build holds each inline function it uses, and the linker keeps the first copy. So the map
    names the first unit that used one: this unit has a call of it, and no unit in front has one."""
    own = rows(unit)
    full = undecorated(sorted({row.name for row in own}))
    text = {name: short(spelling) for name, spelling in full.items()}
    held = {re.sub(r" ?const$", "", full[row.name]) for row in own if row.ours}

    def told(row: Row) -> bool:
        """The game's authors wrote it, or ours has its twin of the library with or without const: an object is const, or is not."""
        name = full[row.name]
        return not re.match(r"std::|\[thunk\]|.*`(?:vector|scalar) deleting", name) \
            or row.ours is None and name.startswith("std::") and re.sub(r" ?const$", "", name) in held

    inline = [row for row in own if (row.ours or row.debug).kind == "inline" and told(row)]
    called = {plain(call) for row in own if row.ours for _, call in row.ours.calls}
    lost = [row for row in inline if row.verdict == ABSENT and plain(row.name) not in called]
    moved = [row for row in inline if row.verdict == ABSENT and plain(row.name) in called]
    extra = [row for row in inline if row.verdict == NEW or not row.used]
    print(f"[{unit}: {len(lost)} inline functions used first here in 2002 and not by ours, {len(extra)} the other way]")
    for row in lost:
        print(f"  lost    {text[row.name]}")
    for row in moved:
        print(f"  called  {text[row.name]}  [ours stands in a source file, that of 2002 in a header]")
    for row in extra:
        callers = [text[other.name] for other in own if other.ours and any(call == row.name for _, call in other.ours.calls)]
        print(f"  extra   {text[row.name]}  [{f'first in {row.debug.unit}' if row.debug else 'nowhere in 2002'}]"
              f"  called by {', '.join(callers[:4]) or 'none'}")
    for row in own:
        if row.verdict == ABSENT and row.debug.kind in ("ordinary", "static"):
            print(f"  absent  {text[row.name]}")
    # ?name@class@@signature: the same behind the name, with the same calls, is one function under two names.
    for row in own:
        for other in own if row.verdict == NEW and not row.name.startswith(("_", "??")) else ():
            if other.verdict == ABSENT and plain(other.name).partition("@")[2] == plain(row.name).partition("@")[2] \
                    and row.ours.size in other.debug.sizes and [at for at, _ in row.ours.calls] == list(other.debug.calls):
                print(f"  name    {text[row.name]}  [{text[other.name]} in 2002]")
    for row in own:
        if row.ours and row.debug and len(row.ours.calls) < len(row.debug.calls):
            print(f"  calls   {text[row.name]}  {len(row.ours.calls)}, {len(row.debug.calls)} in 2002")
    return bool(lost or extra)


def hexadecimal(offsets: Sequence[int]) -> str:
    return " ".join(f"{at:x}" for at in offsets) or "none"


def ends(row: Row) -> tuple[list[int], list[int], int, int]:
    """The calls of both sides, and how many agree from the front by their offset and from the back by the distance to the call behind."""
    ours, debug = [at for at, _ in row.ours.calls], list(row.debug.calls)
    front = next((i for i, (a, b) in enumerate(zip(ours, debug)) if a != b), min(len(ours), len(debug)))
    back = 0
    while back < min(len(ours), len(debug)) - front and ours[-1] - ours[-1 - back] == debug[-1] - debug[-1 - back]:
        back += 1
    return ours, debug, front, back


@dataclass(frozen=True, slots=True)
class Stretch:
    """A part of our function that the debug build has otherwise. It ends at a call, or at the end of the function."""
    start: int
    end: int
    here: tuple[tuple[int, str], ...]       # each of our calls in it: the distance from the call in front, the name; "" is the end
    there: tuple[int, ...]                  # the distances of 2002
    more: int                               # bytes, there


#: What one step of the alignment takes from both sides: a call for a call, or one call for up to four.
STEPS = ((1, 1), (1, 2), (2, 1), (1, 3), (3, 1), (1, 4), (4, 1))


def aligned(here: Sequence[tuple[int, str]], there: Sequence[int]) -> list[tuple[int, int, int, int]]:
    """(i, a, j, b): our a calls from the i-th on stand for the b of 2002 from the j-th on. The distances decide, since the map does not
    say what a function calls."""
    away = abs(len(here) - len(there)) + 12
    best, back = {(0, 0): 0.0}, {}
    ours, theirs = [0, *accumulate(at for at, _ in here)], [0, *accumulate(there)]
    for i in range(len(here) + 1):
        for j in range(max(0, i - away), min(len(there), i + away) + 1):
            if (cost := best.get((i, j))) is None:
                continue
            for a, b in STEPS:
                if i + a > len(here) or j + b > len(there):
                    continue
                more = abs(theirs[j + b] - theirs[j] - ours[i + a] + ours[i])
                step = 0.0 if a == b and (not more or more == 3 and here[i][1] == "__assert") else 1 + 0.7 * (a + b - 2) + min(more, 60) / 30
                if cost + step < best.get((i + a, j + b), 1e9):
                    best[i + a, j + b], back[i + a, j + b] = cost + step, (i, a, j, b)
    at, steps = (len(here), len(there)), []
    while at != (0, 0):
        if at not in back:                                  # one side has more than four times the calls
            return [(0, len(here), 0, len(there))]
        steps.append(back[at])
        at = back[at][0], back[at][2]
    return steps[::-1]


def apart(row: Row) -> list[Stretch]:
    """The stretches of our function that the debug build does not have so."""
    if row.verdict not in (SIZE, CALLS):
        return []
    places = [0, *(at for at, _ in row.ours.calls), row.ours.size]
    here = [(end - start, name) for start, end, name in zip(places, places[1:], [*(name for _, name in row.ours.calls), ""])]
    debug, found = [0, *row.debug.calls], []
    tail = row.debug.sizes[-1] - debug[-1]
    if 0 <= tail - here[-1][0] < len(row.debug.sizes):      # the linker's room behind it
        tail = here[-1][0]
    there = [end - start for start, end in zip(debug, debug[1:])] + [tail]
    for i, a, j, b in aligned(here, there):
        ours, theirs = tuple(here[i:i + a]), tuple(there[j:j + b])
        more = sum(theirs) - sum(at for at, _ in ours)
        if a != b or more and not row.ours.renumbers(places[i + a], more):
            found.append(Stretch(places[i], places[i + a], ours, theirs, more))
    return found


def lines(row: Row) -> list[tuple[int, int]]:
    """The assertions that stand on another line there, which `apart` leaves out: our call, and the bytes more."""
    ours, debug = [at for at, _ in row.ours.calls], list(row.debug.calls)
    if len(ours) != len(debug):
        return []
    return [(at, more) for at, before, there, front in zip(ours, [0, *ours], debug, [0, *debug])
            if (more := there - front - at + before) and row.ours.renumbers(at, more)]


def code_of(row: Row, object_: coff.Coff | None = None) -> bytes:
    """Our bytes of the function. A new object can come while many functions are looked at: then they hand over the one that they have."""
    object_ = object_ or object_of(row.unit)
    own = next(s for s in object_.symbols if s.name == row.ours.name and s.section > 0)
    return bytes(object_.sections[own.section - 1].data[own.value:own.value + row.ours.size])


@cache
def signatures() -> set[str]:
    """Name and class of the functions of the debug map, without instances of templates."""
    return {name.partition("@@")[0] for name in debug_shapes()[1] if "?$" not in name.partition("@@")[0]}


def reasons(row: Row, code: bytes = b"") -> dict[tuple[int, int], str]:
    """The stretches that 2002 has otherwise -> a rule of thumb that fits, or ""."""
    code, common = code or code_of(row), debug_shapes()[1]
    changed = [(at, plain(name) not in common and plain(name).partition("@@")[0] in signatures()) for at, name in row.ours.calls]
    found = {}
    for one in apart(row):
        later = [other for at, other in changed if at >= one.end][:8]
        found[one.start, one.end] = "" if len(one.here) != len(one.there) else thumb.reason(code, one.start, one.end, one.more, later, bool(found))
    return found


def remark(reason: str) -> str:
    return f" (rule of thumb: the {reason})" if reason else ""


def within(function: Compiled) -> tuple[str, ...]:
    """What a function calls, without the check of the stack at its end."""
    calls = [name for _, name in function.calls]
    if calls and calls[-1] == "__chkesp" and function.size - function.calls[-1][0] < 16:
        calls.pop()
    return tuple(calls)


def written_out(row: Row, helpers: dict[tuple[str, ...], list[str]]) -> list[tuple[int, int, list[str]]]:
    """Where 2002 has one call and ours all calls of a helper, in its order: the offsets of our first and last call, the helpers."""
    if row.verdict not in (SIZE, CALLS):
        return []
    names = [name for _, name in row.ours.calls]
    ours, debug = [0, *(at for at, _ in row.ours.calls)], [0, *row.debug.calls]
    distances = [[end - start for start, end in zip(side, side[1:])] for side in (ours, debug)]
    found = []
    for tag, first, last, there, end in difflib.SequenceMatcher(None, *distances, autojunk=False).get_opcodes():
        most = (last - first) - (end - there) + 1           # calls of a helper that makes the counts agree; fewer if ours has more besides
        if tag != "equal":
            found += [(ours[at + 1], ours[at + length], sorted(set(which) - {row.name}))
                      for length in range(2, most + 1) for at in range(first, last - length + 1)
                      if (which := helpers.get(tuple(names[at:at + length]))) and set(which) != {row.name}]
    return found


def explained(row: Row) -> str:
    """For the list of a unit: a mark at a function where a rule of thumb fits every place."""
    why = reasons(row) if row.verdict in (SIZE, CALLS) else {}
    return f"  [rule of thumb: the {', the '.join(dict.fromkeys(why.values()))}]" if why and all(why.values()) else ""


def detail(row: Row, verbose: bool) -> None:
    """The stretch of the function that differs, with our statements; --verbose lists all calls."""
    print(f"[shape {row.name} [{row.unit}]: ours {f'{row.ours.size:#x}' if row.ours else '-'}, "
          f"debug build {room(row.debug)}]")
    if row.ours is None:
        print(f"  {ABSENT}. The debug build has it as {row.debug.kind}; calls: {hexadecimal(row.debug.calls)}")
        return
    ours, debug, front, back = ends(row)
    lines = source_map(object_of(row.unit), row.name)
    if verbose:
        for at, (offset, name) in enumerate(row.ours.calls):
            other = debug[at] if at < front else debug[at - len(ours)] if at >= len(ours) - back else None
            print(f"  {offset:5x} {f'{other:x}' if other is not None else '-':>5}  {name}")
    if row.verdict in (EQUAL, UNUSED):
        print(f"  equal: the size, and {len(ours)} calls at the same offsets{row.note}")
        return
    first, last = front, len(ours) - back                   # our calls first..last-1 have no partner
    start = ours[front - 1] if front else 0
    limits = (ours[last] if back else row.ours.size, debug[len(debug) - back] if back else row.debug.sizes[-1])
    if first < len(ours):
        there = (f"call {first + 1} of the debug build's {len(debug)} at +{debug[first]:x}" if first < len(debug)
                 else f"the debug build has only {len(debug)}")
        print(f"  first difference: our call {first + 1} of {len(ours)} stands at +{ours[first]:x}, {there}: "
              f"{row.ours.calls[first][1]}")
    elif first < len(debug):
        print(f"  first difference: the debug build has {len(debug) - first} more calls, the first at +{debug[first]:x}")
    else:
        print(f"  first difference: behind the last call at +{start:x}")
    why = reasons(row)
    if len(ours) == len(debug) and last > first:
        for (here, there), (end, other), call in zip(zip([0, *ours], [0, *debug]), zip(ours, debug), row.ours.calls):
            if (more := other - there - (end - here)):
                print(f"  +{here:x} to +{end:x}, the call of {call[1]}: {abs(more)} byte{'s' * (abs(more) > 1)} "
                      f"{'more' if more > 0 else 'fewer'} there, {other - there:#x} for {end - here:#x}{remark(why.get((here, end), ''))}")
                show(lines, here, end)
    else:
        stretch(lines, start, limits, ours[first:last], debug[first:len(debug) - back])
        for (here, end), reason in why.items():
            print(f"  of these, +{here:x} to +{end:x}{remark(reason) or ' (no rule of thumb fits)'}")
    if back and row.ours.size - ours[-1] + debug[-1] not in row.debug.sizes:
        print("  the code behind the last call differs too")


def stretch(lines: SourceMap | None, start: int, ends: tuple[int, int], ours: list[int], debug: list[int]) -> None:
    print(f"  +{start:x} to +{ends[0]:x} of ours ({ends[0] - start:#x} bytes, calls inside: {hexadecimal(ours)}) is "
          f"+{start:x} to +{ends[1]:x} there ({ends[1] - start:#x} bytes, calls inside: {hexadecimal(debug)})")
    show(lines, start, ends[0])


def show(lines: SourceMap | None, start: int, end: int) -> None:
    if lines is None:
        print("  (no source line: the compiler or its library made this function)")
        return
    seen = {statement.line: statement for statement in lines.active_at(start)}
    seen |= {statement.line: statement for statement in lines.statements if start < statement.offset < end}
    for statement in seen.values():
        print(f"  +{statement.offset:<4x} {lines.heading(statement)}")


def run(args: argparse.Namespace) -> int:
    known = sources()
    units = [target for target in args.target if target in known] if args.target else list(known)
    make(units)
    if args.helpers:
        if unknown := [target for target in args.target if target not in known]:
            die(f"--helpers wants units with source, not {', '.join(unknown)}")
        return 1 if sum([helpers(unit) for unit in units]) else 0
    if len(args.target) == 1:
        found = rows(units[0]) if units else functions(args.target[0])
        if len(found) == 1 and not units and found[0].debug:
            detail(found[0], args.verbose)
        else:
            print("\n".join(row.text() + explained(row) for row in found))
    else:
        found = everything(units)
        for target in args.target:
            if target not in known:
                own = functions(target)
                print("\n".join(row.text() for row in own))
                found += own
    print(f"[shape: {counts(found)}]")
    return 1 if any(row.verdict not in (EQUAL, NEW) for row in found) else 0
