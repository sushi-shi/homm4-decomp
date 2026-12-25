"""homm4.mac.tree - what a function of ours reaches, and where the calls of its Mac pair stand in that.

    decomp() { a(); }           the tree of decomp:   a
    a() { b(); b(); }                                 +- b
    b() { c(); }                                      |  +- c
                                                      +- b
                                                         +- c

A compiler copies some helpers into their callers and leaves other calls standing, so the calls of any program are a cut through this
tree: `a`, or `b b`, or `c c`, or `b c`. `laid` finds the cut that explains most calls of the Mac function.
"""
from __future__ import annotations

import re
from functools import cache, lru_cache
from typing import NamedTuple

from homm4.mac import ours

DEEP, LONG = 6, 2500
#: The names of the C library and of the compilers' own helpers, there and here.
SAME = {"__nw__FUl": "??2@YAPAXI@Z", "__nwa__FUl": "??2@YAPAXI@Z", "__dl__FPv": "??3@YAXPAX@Z", "__dla__FPv": "??3@YAXPAX@Z",
        "__dynamic_cast": "___RTDynamicCast", "stricmp": "__stricmp", "strnicmp": "__strnicmp", "__fpclassifyd": "__finite"}
#: A string from a constant is copied into the caller on the Mac and leaves these.
NOISE = {"strlen", "strcpy", "__nwa__FUl", "__dla__FPv", "__throw", "__end__catch", "__register_global_object", "__unexpected"}
RUNTIME = re.compile(r"\?\?_|\?\?[23]@|_\w")


class Item(NamedTuple):
    key: str            # call NAME, virtual SLOT
    name: str | None    # of a call
    end: int            # the item behind its last descendant
    depth: int


def library(name: str) -> bool:
    """Whether it belongs to the libraries or to what a compiler writes itself. The parameters do not matter: the game takes strings, too."""
    return name in ours.source().library or RUNTIME.match(name) is not None


def expands(name: str, unit: str) -> bool:
    """Whether a compiler can copy this function into another one of the unit."""
    function = ours.source().functions.get(name)
    return function is not None and (function.kind == "inline" or function.unit == unit) and not library(name)


@lru_cache(None)
def items(name: str) -> tuple[Item, ...]:
    """The tree, each function before what it calls."""
    source, found = ours.source(), []
    if name not in source.functions:            # of a library that has no object here
        return ()
    unit = source.functions[name].unit

    def add(function: ours.Function, above: tuple[str, ...]) -> None:
        for event in function.events:
            if event.kind == "call":
                at = len(found)
                found.append(None)
                if len(above) < DEEP and len(found) < LONG and event.what not in above and expands(event.what, unit):
                    add(source.functions[event.what], (*above, event.what))
                found[at] = Item(f"call {event.what}", event.what, len(found), len(above) - 1)
            elif event.kind == "virtual":
                found.append(Item(f"virtual {event.what}", None, len(found) + 1, len(above) - 1))

    add(source.functions[name], (name,))
    return tuple(found)


@cache
def reached(name: str, depth: int = 5) -> frozenset[str]:
    """Every function that this one calls, itself or through what it calls, however that is defined."""
    source, found, open_ = ours.source(), set(), {name}
    for _ in range(depth):
        open_ = {event.what for one in open_ if one in source.functions for event in source.functions[one].events
                 if event.kind == "call"} - found
        found |= open_
    return frozenset(found)


@lru_cache(None)
def room(name: str) -> float:
    """What the function can have at most on the Mac: a compiler copies what it calls, but it writes nothing of its own. Every pair that
    the virtual tables or the order in the file give is within this."""
    functions = ours.source().functions
    inside = [item.name for item in items(name) if item.name in functions]
    templates = {one for item in set(inside) if library(item) for one in reached(item, 4) if one in functions}
    return 64 + 1.6 * (functions[name].size + sum(functions[item].size for item in inside) + sum(functions[one].size for one in templates))


def laid(there: list[str | None], here: tuple[Item, ...], weights: dict[str, float]) -> list[tuple[int, int]]:
    """The best cut: pairs of an index of `there` and an index of `here`, both rising, no item inside of another.

    `there` holds the key of each event, or None where nobody knows its name. best[i][j] is the most that the items from i on can explain
    of the events from j on. It differs from best[i + 1] only where item i has a pair, so most rows are the same list."""
    wide = len(there)
    place: dict[str, list[int]] = {}
    for index, key in enumerate(there):
        if key is not None:
            place.setdefault(key, []).append(index)
    best: list[list[float]] = [[0.0] * (wide + 1)] * (len(here) + 1)
    for index in range(len(here) - 1, -1, -1):
        item, row = here[index], best[index + 1]
        if columns := place.get(item.key):
            gain, behind, fresh = weights.get(item.key, 1.0) - 0.02 * item.depth, best[item.end], None
            for column in columns:
                value = behind[column + 1] + gain
                if value > row[column]:
                    if fresh is None:
                        row = fresh = list(row)
                    at = column
                    while at >= 0 and fresh[at] < value:
                        fresh[at] = value
                        at -= 1
        best[index] = row
    found, index, column = [], 0, 0
    while index < len(here) and column < wide and best[index][column] > 0:
        value = best[index][column]
        if value == best[index][column + 1]:
            column += 1
        elif value == best[index + 1][column]:
            index += 1
        else:
            found.append((column, index))
            index, column = here[index].end, column + 1
    return found
