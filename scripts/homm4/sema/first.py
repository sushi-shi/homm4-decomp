"""homm4.sema.first - inline functions that a unit of ours uses, and its object of the debug build of 2002 cannot have used.

A debug object holds every inline function that it uses, instances of templates too, and LINK keeps the copy of the first
object. So the unit under which the debug map lists an inline function is its first user in the order of the link:

    link order:   abstract_town     army          combat_header_table   creature_array
    the map:                                      get<char>
    ours:                           get<char>     get<char>             get<char>
                                    ^ wrong: army comes first, and the map does not list it there

What army calls is another function: another type, another helper, or a statement of a later version.

    build/debug/UNIT.obj + config/symbols/shapes.tsv --> build/sema/first-users.tsv

One row for each caller: `caller` is our function that needs the inline one, `beside` how that caller agrees with 2002. Where the
caller is `equal`, only the name of the function that it calls can be wrong. Rows of inline functions that only others of the list
call are left out: they go with their callers. It is evidence only.

`sisters` is the narrow part of it, for `homm4 debt`: the called function has a sister that the unit did use, so the call is that one.

`--lost` is the other direction: inline functions that the object of 2002 holds and nothing of ours calls, with the place of the caller.
"""
from __future__ import annotations

import argparse
import re
import sys
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from typing import NamedTuple

from homm4.build import debug_link
from homm4.compile import claims
from homm4.core import tables, tsv
from homm4.core.project import ROOT, sources
from homm4.model import plain
from homm4.sema import brief, shape
from homm4.sema.function import source_map

TABLE = ROOT / "build/sema/first-users.tsv"
JOBS = 6
#: A member function: its name, its class, `B` if it is const, its result and parameters.
MEMBER = re.compile(r"\?(\w+@|\?[0-9A-Z])(.+)@@[AIQU]([AB])E(.+)")
#: A member of a class template: an object holds these together, in the order of the class.
GROUPED = re.compile(r"\?(\w+@|\?_?[0-9A-Z])(\w+@)*\?\$")
#: The types in a spelled name: instances of templates that hold no other instance, and classes.
TYPES = re.compile(r"\b\w+<[^<>]*>|\bt_\w+")
#: The ways out of a counted pointer: p.get(), the conversion, p->, *p.
WAYS = {"get@", "?B", "?C", "?D"}


class Early(NamedTuple):
    name: str           # the inline function
    first: str          # its first user in 2002
    unit: str           # ours, before it in the link
    caller: str         # "" if a table or an address needs it, and no call
    beside: str         # the verdict of `sema shape` about the caller


def early(unit: str) -> list[Early]:
    """The inline functions that this unit uses too early, with the functions that call them."""
    rows = [row for row in shape.rows(unit) if row.ours is not None]
    late = {plain(row.name): row for row in rows if not row.used and row.debug.kind == "inline"}
    callers = defaultdict(list)
    for row in rows:
        for name in {plain(name) for _, name in row.ours.calls} & late.keys():
            callers[name].append(row)
    found = []
    for name, row in late.items():
        if roots := [caller for caller in callers[name] if plain(caller.name) not in late]:
            found += [Early(row.name, row.debug.unit, unit, caller.name, caller.verdict) for caller in roots]
        elif not callers[name]:
            found.append(Early(row.name, row.debug.unit, unit, "", ""))
    return found


class Lost(NamedTuple):
    name: str               # the inline function
    unit: str
    known: bool             # whether its neighbours tell the place of its caller
    callers: list[str]      # the functions of 2002 at that place, or of the unit, that differ from ours or that we do not have


def lost(unit: str) -> list[Lost]:
    """The inline functions that 2002's object holds and nothing of ours calls.

    Behind its ordinary functions an object has the inline ones in the order of their first use, so the caller stands between
    the callers of the neighbours. If all functions there count as equal, one of them has a wrong call of the same length:

        2002    f  is_x  g  h  |  incr  find  width         find is lost; its caller is f, is_x or g,
        ours    f        g  h  |  incr        width         and is_x is the one that we do not have
                ^incr    ^width
    """
    rows, shapes = shape.rows(unit), shape.debug_shapes()[0].get(shape.original(unit), {})
    ours, verdict = [row for row in rows if row.ours], {plain(row.name): row.verdict for row in rows}
    ordinary = [plain(name) for name, one in shapes.items() if one.kind in ("ordinary", "static")]
    inline = [plain(name) for name, one in shapes.items() if one.kind == "inline"]
    user = {}               # inline function -> the first ordinary one that needs it, through others too
    for row in sorted(ours, key=lambda row: row.ours.kind == "inline"):
        for _, name in row.ours.calls:
            user.setdefault(plain(name), user.get(plain(row.name), "") if row.ours.kind == "inline" else plain(row.name))
    missing = {name for name in inline if verdict.get(name) == shape.ABSENT and name not in user and name[:4] not in ("??_E", "??_G")}
    single, found = [name for name in inline if not GROUPED.match(name) and (name in missing or user.get(name) in ordinary)], []
    for name in inline:
        if name in missing:
            at = single.index(name) if name in single else None
            near = [] if at is None else [next((ordinary.index(user[one]) for one in side if one in user), None)
                                          for side in (single[at::-1], single[at:])]
            known = None not in near and near == sorted(near) != []
            among = ordinary[near[0]:near[1] + 1] if known else ordinary
            found.append(Lost(name, unit, known, [one for one in among if verdict.get(one) != shape.EQUAL]))
    return found


def print_lost(units: list[str], found: list[Lost]) -> None:
    """One line for each type that ours does not have in the unit, then the others: first those that no changed function explains.
    A thunk is no call: it has the size of a class in its name, and that is all it says."""
    names = {unit: [row.name for row in shape.rows(unit) if row.ours] for unit in {one.unit for one in found}}
    text = brief.spelled(sorted({name for some in names.values() for name in some} | {name for one in found for name in (one.name, *one.callers)}))
    have = {unit: {kind for name in some for kind in TYPES.findall(text[name])} for unit, some in names.items()}
    types, left = defaultdict(Counter), []
    found = [one for one in found if not text[one.name].startswith("[thunk]")]
    for one in found:
        if strange := [kind for kind in TYPES.findall(text[one.name]) if kind not in have[one.unit]]:
            types[one.unit][strange[0]] += 1
        else:
            left.append(one)
    for unit, count in types.items():
        print(f"{unit}: of types that only 2002 has: {', '.join(f'{kind} ({number})' for kind, number in count.items())}")
    for one in sorted(left, key=lambda one: (bool(one.callers), not one.known)):
        callers = [text[name].partition("(")[0] for name in one.callers]
        print(f"{one.unit}: {text[one.name]}\n    " + (f"called {'there by' if one.known else 'by'} one of {len(callers)} that differ: "
              f"{', '.join(callers[:4])}{', ...' * (len(callers) > 4)}" if callers else
              f"every function {'there' if one.known else 'of the unit'} counts as equal: one of them calls it, or an inline function that is lost, too"))
    print(f"[first: {len(units)} units, {len(found)} inline functions lost: {len(found) - len(left)} of types that only 2002 has, "
          f"{sum(not one.callers for one in left)} where every function counts as equal]")


@cache
def members() -> dict[str, list[tuple[str, str, str, str]]]:
    """Class -> (name, const, plain name, unit) of its member functions in the debug map."""
    found = defaultdict(list)
    for name, one in shape.debug_shapes()[1].items():
        if match := MEMBER.fullmatch(name):
            found[match[2]].append((match[1], match[3], name, "" if one.kind == "ordinary" else one.unit))
    return dict(found)


def sisters(unit: str) -> list[tuple[str, str, int, str]]:
    """(detail, file, line, text) of our calls of an inline function that no object of 2002 up to this one had, although it had a sister:
    another way out of the counted pointer, or the same function with or without const.

        first held in 2002 by           player: operator*           score_computer: get()
        our player.cpp                  (*garrison).get()     <-    not called there: **garrison

    Equal sizes do not show such a call: both are as long. The detail says whether 2002 has the statement as ours has it."""
    nearest, order = debug_link.nearest(unit), {name: at for at, (name, _, _) in enumerate(tables.debug_units())}
    if nearest is None or (last := order.get(shape.original(unit))) is None:
        return []
    object_, common, wrong = shape.object_of(unit), shape.debug_shapes()[1], []
    where = {symbol.name: str(path.relative_to(ROOT)) for symbol, path, _ in claims.functions(object_) if path}

    def there(first: str) -> bool:
        return not first or order.get(first, last + 1) <= last

    for row in shape.rows(unit):
        if row.ours is None or row.debug is None or not row.used or where.get(row.name, "") in {"", *nearest[1]}:
            continue
        stretches = shape.apart(row)
        for at, name in ((at, plain(name)) for at, name in row.ours.calls):
            if (match := MEMBER.fullmatch(name)) is None or (one := common.get(name)) and (one.kind != "inline" or there(one.unit)):
                continue
            family = members().get(match[2], [])
            if one is None and any((other, const) == (match[1], match[3]) for other, const, _, _ in family):
                continue                                    # its parameters or its result changed after 2002
            alike = [other for sister, const, other, first in family if there(first) and other != name
                       and (sister in WAYS and match[1] in WAYS or sister == match[1] and const != match[3])]
            if alike and (source := source_map(object_, row.name)) and (statement := source.active_at(at - 1)):
                changed = any(one.start <= at <= one.end for one in stretches)
                wrong.append(("statement changed" if changed else "", where[row.name], statement[0].line, name, alike))
    text = brief.spelled(sorted({one for *_, name, alike in wrong for one in (name, *alike)}))
    fitting = [(detail, file, line, text[name], [text[other] for other in alike if MEMBER.fullmatch(name)[1] in WAYS
                                                or text[other].removesuffix(" const") == text[name].removesuffix(" const")])
               for detail, file, line, name, alike in wrong]
    return [(detail, file, line, f"{name}   2002 had {', '.join(alike)}") for detail, file, line, name, alike in fitting if alike]


def all_sisters(units: list[str]) -> list[tuple[str, str, int, str]]:
    if old := [unit for unit in units if (nearest := debug_link.nearest(unit)) and nearest[1]]:
        print(f"[debt] {len(old)} units have a debug object of another version, so their changed files are not asked for calls that 2002 lacks: "
              f"{' '.join(old[:12])}{' ...' * (len(old) > 12)}", file=sys.stderr)
    with ProcessPoolExecutor(JOBS) as pool:
        return [one for found in pool.map(sisters, units, chunksize=4) for one in found]


def run(args: argparse.Namespace) -> int:
    there = {unit for unit, _, _ in tables.debug_units()}
    shape.make(args.unit)
    units = args.unit or [unit for unit in sources() if shape.original(unit) in there]
    if args.lost:
        with ProcessPoolExecutor(JOBS) as pool:
            print_lost(units, [one for some in pool.map(lost, units, chunksize=8) for one in some])
        return 0
    with ProcessPoolExecutor(JOBS) as pool:
        found = [one for some in pool.map(early, units, chunksize=8) for one in some]
    names = sorted({name for one in found for name in (one.name, one.caller) if name})
    text = brief.spelled(names)
    # Two instances of a template such as get<short> and get<char> can differ in nothing but the type of the result.
    text |= {name: brief.short(full) for name, full in brief.undecorated([name for name in names if "@@YA" in name], returns=True).items()}
    order = [shape.EQUAL, shape.CALLS, shape.SIZE, shape.NEW, shape.UNUSED, ""]
    found.sort(key=lambda one: (order.index(one.beside), one.name, one.unit))
    if not args.unit:
        tsv.write(TABLE, ["beside", "function", "first", "unit", "caller", "name", "caller_name"],
                  [(one.beside or "no call", text[one.name], one.first, one.unit, text.get(one.caller, "-"), one.name, one.caller or "-")
                   for one in found])
    for one in found[:args.top]:
        print(f"{one.beside or 'no call':<21} {text[one.name]}\n    first in {one.first}; ours in {one.unit}: {text.get(one.caller, '-')}")
    count = Counter(one.beside or "no call" for one in found)
    print(f"[first: {len({one.name for one in found})} inline functions, {len(found)} callers: "
          f"{', '.join(f'{number} {kind}' for kind, number in count.most_common())}]{'' if args.unit else f' --> {TABLE.relative_to(ROOT)}'}")
    return 0


def options(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("unit", nargs="*", help="units; without one, all of them, and the table is written")
    parser.add_argument("--lost", action="store_true", help="the other direction: what the object of 2002 holds and ours never calls")
    parser.add_argument("--top", type=int, default=40, help="rows to print")
    parser.set_defaults(run=run)
