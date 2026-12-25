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
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from typing import NamedTuple

from homm4.core import tables, tsv
from homm4.core.project import ROOT, sources
from homm4.model import plain
from homm4.sema import brief, shape

TABLE = ROOT / "build/sema/first-users.tsv"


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


def run(args: argparse.Namespace) -> int:
    there = {unit for unit, _, _ in tables.debug_units()}
    units = args.unit or [unit for unit in sources() if shape.original(unit) in there]
    with ProcessPoolExecutor(6) as pool:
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
    parser.add_argument("--top", type=int, default=40, help="rows to print")
    parser.set_defaults(run=run)
