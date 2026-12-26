"""homm4.census.link_order - which object of the game every address came from.

LINK placed the objects one behind the other, in the order of their names:

    | unit A: its functions, inline copies, ... template statics | unit B: ... | unit C ...
                                                                 ^
    Every object that includes <locale> ends with the same 32-byte initializer
    of its template statics (`unit$tinit`), and the initializer table of the
    executable lists all of them in link order. They are the fence posts.

A unit's first function is the first initializer behind the fence post, or its
first ordinary function that we can name, whichever comes first. The names say
which object an ordinary function belongs to. An inline function's name says
nothing: the first unit that needs it keeps the only copy.

Template statics that need other template statics come in a later round of the
compiler, so a second initializer (`unit$tinit2`) can follow the fence post. It
only sets guards and calls atexit, and it still belongs to the object in front.

    basis  name    an ordinary function, static function or initializer is known
           order   no function is known, but as many objects as gaps are left here
           moved   the unit stands out of the alphabet's order: all its known functions are of one object
           class   only Complete has the unit; a class of its unnamed namespace names it
           hand    config/retail/unit-names.tsv names it, and says why
           -       only Complete has the unit, and its name is not known: unit_<rva>
           lib     a library behind the game's objects

    homm4 link-order [--write]   -->  config/retail/link-order.tsv
"""
from __future__ import annotations

import argparse
import re
import struct
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict

from homm4.core import tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW

#: mov cl, [guard]; mov al, 1; test al, cl; jne; or cl, al; mov [guard], cl; push offset; call atexit
FENCE = re.compile(rb"\x8a\x0d(....)\xb0\x01\x84\xc8\x75\x08\x0a\xc8\x88\x0d\1\x68....\xe8....\x59\xc3", re.S)
#: The same for several statics: mov al, [guard]; push ebx; mov bl, 1; test; jne; or; mov [guard], al; push; call; ...
SEVERAL = re.compile(rb"\xa0....\x53\xb3\x01\x84.\x75\x07\x0a\xc3\xa2....\x68....\xe8....(?:\xa0....\x83\xc4\x04"
                     rb"\x84.\x75\x07\x0a\xc3\xa2....\x68....\xe8....)*\x83\xc4\x04\x5b\xc3", re.S)
#: The same of creature_array, the one object of /Ob1: there the calls of atexit stand in functions of their own.
CALLED = re.compile(rb"\xa0....\x53\xb3\x01(?:(?:\xa0....)?\x84.\x75\x07\x0a.\xa2....\xe8....)+\x5b\xc3", re.S)
#: A thunk: it moves `this` and jumps, or jumps through a slot of the virtual table (`vcall').
THUNK = re.compile(rb"(?:\x83\xe9.|\x81\xe9....)\xe9....|\x8b\x01\xff(?:\x60.|\xa0....)", re.S)
#: A function of the unnamed namespace, or a member of a class there: only its own object can hold it.
PRIVATE = re.compile(r"\?{1,2}\w+@\?%C:\\work\\game\\", re.I)
#: The class names of an unnamed namespace hold the path of the source file.
SCOPE = re.compile(rb"\.\?A[^\0]*?game\\(\w+)\.\w+?\d+@[^\0]*\0", re.I)

#: Members of zlib whose first function homm4-symbols does not name.
ZLIB = {"deflate": 0x4D3E70, "uncompr": 0x4D5860, "compress": 0x4D58F0}
#: What stands behind the game's objects, by the first function of each part.
LIBRARIES = ((0x4D9850, "imports", "directx"), (0x4D9860, "mss_cleanup", "mss32"), (0x4D9880, "mss_imports", "mss32"),
             (0x4D9886, "version_imports", "version"), (0x4DF7B0, "runtime", "libcmt"))
END = 0x4D3E70          # behind the last object of the game; zlib follows


def fences(image: Pe) -> list[int]:
    """The initializers that set the guard of <locale>'s static first, by address. An object whose
    other template statics are ready in the same round has them all in one: mov al, [guard]; push ebx; ..."""
    code = {rva: image.read(rva, 0x20) for rva in initializers(image) if rva < END}
    guards = Counter(match[1] for text in code.values() if (match := FENCE.fullmatch(text)))
    guard, _ = guards.most_common(1)[0]     # other statics have such code too, each with its own guard
    return sorted(rva for rva, text in code.items() if text.startswith((b"\x8a\x0d" + guard, b"\xa0" + guard)))


def initializers(image: Pe) -> dict[int, int]:
    """The table of static initializers (.CRT$XC*) at the start of .data: function -> place."""
    at, table = image.section(".data").rva, {}
    while image.dword(at) == 0:
        at += 4
    while value := image.dword(at):
        table[value - image.base] = len(table)
        at += 4
    return table


def later_rounds(image: Pe, posts: list[int]) -> set[int]:
    """The initializers of further template statics that stand behind an object's own fence post."""
    table, sizes = list(initializers(image)), {function.rva: function.size for function in tables.functions()}
    found: set[int] = set()
    for before, rva in zip(table, table[1:]):
        code = image.read(rva, sizes[rva])
        if (before in posts or before in found) and rva not in posts and any(
                form.fullmatch(code) for form in (FENCE, SEVERAL, CALLED)):
            found.add(rva)
    return found


def in_order(places: list[int]) -> set[int]:
    """Indices of a longest subsequence that never falls."""
    ends, last, before = [], [], []
    for index, place in enumerate(places):
        at = bisect_right(ends, place)
        ends[at:at + 1], last[at:at + 1] = [place], [index]
        before.append(last[at - 1] if at else None)
    kept, index = set(), last[-1]
    while index is not None:
        kept.add(index)
        index = before[index]
    return kept


def unnamed_classes(image: Pe) -> dict[str, set[int]]:
    """unit -> the virtual functions of the classes in its unnamed namespace."""
    words, result = defaultdict(list), defaultdict(set)
    for name in (".rdata", ".data"):
        section = image.section(name)
        data = image.read(section.rva, section.stored // 4 * 4)
        for index, (value,) in enumerate(struct.iter_unpack("<I", data)):
            words[value - image.base].append(section.rva + 4 * index)
    section = image.section(".data")
    for match in SCOPE.finditer(image.read(section.rva, section.stored)):
        descriptor = section.rva + match.start() - 8
        for field in words[descriptor]:
            for slot in words[field - 12]:      # the locator in front of a vftable
                at = slot + 4
                while image.in_text(function := image.dword(at) - image.base):
                    result[match[1].decode().lower()].add(function)
                    at += 4
    return result


def derive(image: Pe) -> list[tuple[str, int, str, str]]:
    starts = [function.rva for function in tables.functions()]
    sizes = {function.rva: function.size for function in tables.functions()}
    units = [unit for unit, lib, _ in tables.debug_units() if lib == "-"]
    place = {unit: index for index, unit in enumerate(units)}
    fenced = {unit for unit, _, fence in tables.debug_units() if fence}
    posts, table = fences(image), initializers(image)
    # The name of a fence post was itself derived from an order of the units, so it proves nothing.
    known = [(name.rva, place[name.unit]) for _, name in sorted(tables.names().items())
             if (name.kind in ("ordinary", "static", "init") or PRIVATE.match(name.name)) and name.unit in place and name.rva < END
             and name.rva not in posts]
    kept = in_order([unit for _, unit in known])
    print(f"[link-order] {len(known):,} functions name their object; {len(known) - len(kept)} are out of order "
          "(folded, or no longer ordinary)")
    first, holds = {}, defaultdict(list)
    for index in sorted(kept):
        rva, unit = known[index]
        first.setdefault(unit, rva)
    segment = {unit: bisect_left(posts, rva) for unit, rva in first.items()}
    for unit, at in segment.items():
        holds[at].append(unit)
    # An initializer is named by its place in the debug map. When it is all that two objects would share one fence post for, the
    # first of them does not exist any more: the initializer is that of the second.
    proven = {place[name.unit] for name in tables.names().values() if name.kind != "init" and name.unit in place}
    for inside in holds.values():
        for unit in [unit for unit in inside if len(inside) > 1 and units[unit] in fenced and unit not in proven]:
            inside.remove(unit)
            del first[unit]
    result = {unit: (rva, "name") for unit, rva in first.items()}
    later = later_rounds(image, posts)
    entries = sorted(table.keys() - later)

    def opening(at: int, limit: int) -> int:
        """The first initializer behind fence post `at` - 1, or `limit` when none is in front of it."""
        low = posts[at - 1] + sizes[posts[at - 1]] if at else image.text.rva
        found = bisect_left(entries, low)
        return min(limit, entries[found]) if found < len(entries) else limit

    # A function that is new in Complete names no object. An ordinary one cannot belong to the object in front of the
    # fence post, so it is the first of the unit behind it.
    orphans = sorted(name.rva for name in tables.names().values()
                     if name.kind in ("ordinary", "static") and name.unit not in place and name.rva < END)

    def orphan(at: int, limit: int) -> int:
        """The first ordinary function without an object behind fence post `at` - 1, or `limit`."""
        low = posts[at - 1] if at else image.text.rva
        found = bisect_right(orphans, low)
        return min(limit, orphans[found]) if found < len(orphans) else limit

    def with_inline(unit: int, at: int, start: int) -> int:
        """`start`, or the inline functions right in front of it that the debug map first finds in this unit."""
        while (rva := starts[bisect_left(starts, start) - 1]) > (posts[at - 1] if at else 0):
            name = tables.names().get(rva)
            if name is None or name.kind != "inline" or name.unit != units[unit] or THUNK.fullmatch(image.read(rva, sizes[rva])):
                break
            start = rva
        return start

    for at, inside in holds.items():
        unit = min(inside)
        result[unit] = (with_inline(unit, at, opening(at, orphan(at, first[unit]))), "name")

    def behind(gap: int) -> list[int]:
        """The functions from fence post `gap` - 1 up to and with fence post `gap`."""
        return starts[bisect_right(starts, posts[gap - 1]):bisect_right(starts, posts[gap])]

    def around(gap: int) -> tuple[int, int]:
        """The nearest units of the debug map on both sides of an empty gap."""
        return (max((unit for at, inside in holds.items() if at < gap for unit in inside), default=-1),
                min((unit for at, inside in holds.items() if at > gap for unit in inside), default=len(units)))

    empty = [at for at in range(len(posts)) if at not in holds]
    classes = {unit: members for unit, members in unnamed_classes(image).items() if unit not in place}
    owner = {}
    for unit, members in classes.items():
        # The first gap in the alphabet's place: inline functions may stand behind the unit's own fence post.
        for gap in empty:
            low, high = around(gap)
            if units[low] < unit < units[high] and members & set(behind(gap)):
                owner[gap] = unit
                break
    inline = {name.rva for name in tables.names().values() if name.kind in ("inline", "thunk")}
    inline |= {rva for rva in starts if THUNK.fullmatch(image.read(rva, sizes[rva]))}
    destructors = {rva for rva, name in tables.names().items() if name.name.endswith("$dtor")}
    extra = []
    for at in empty:
        if at and at - 1 in empty:
            continue
        run = [at]
        while run[-1] + 1 in empty:
            run.append(run[-1] + 1)
        low, high = around(at)
        lost = [unit for unit in range(low + 1, high) if units[unit] in fenced] or list(range(low + 1, high))
        free = [gap for gap in run if gap not in owner]
        for gap in run:
            start = opening(gap, posts[gap])
            if start == posts[gap]:
                # No initializer of its own. Inline functions behind a fence post still belong to the object
                # in front of it, and so does everything up to its later rounds. So do the destructors of
                # static objects: they stand behind the initializer that registers them.
                before = classes.get(owner.get(gap - 1), set())
                between = behind(gap)
                last = max((index + 1 for index, rva in enumerate(between) if rva in later and rva < posts[gap]), default=0)
                start = next(rva for rva in between[last:] if rva not in inline and rva not in destructors
                             and rva not in before)
            if gap in owner:
                extra.append((owner[gap], start, "-", "class"))
            elif len(lost) == len(free):
                result[lost[free.index(gap)]] = (start, "order")
            else:
                extra.append((f"unit_{start:x}", start, "-", "-"))
    missing = [unit for unit in range(len(units)) if unit not in result]
    rows = [(units[unit], start, "-", basis) for unit, (start, basis) in result.items()] + extra
    # An object may have moved: every function we can name in an unnamed unit belongs to one that has no other
    # place. Initializers do not count: their names follow from the order.
    begins = sorted(start for _, start, _, _ in rows)
    inside = defaultdict(set)
    for rva, unit in known:
        if tables.names()[rva].kind == "init":
            continue
        inside[begins[bisect_right(begins, rva) - 1]].add(unit)
    moved = {start: owners.pop() for start, owners in inside.items() if len(owners) == 1}
    rows = [(units[moved[start]], start, lib, "moved") if basis == "-" and moved.get(start) in missing
            else (unit, start, lib, basis) for unit, start, lib, basis in rows]
    given = tables.unit_names()
    if lost := given.keys() - {start for _, start, _, _ in rows}:
        raise SystemExit(f"{tables.UNIT_NAMES}: no unit starts at " + ", ".join(map(hex, sorted(lost))))
    rows = [(given[start], start, lib, "hand") if start in given else (unit, start, lib, basis)
            for unit, start, lib, basis in rows]
    if twice := [unit for unit, count in Counter(row[0] for row in rows).items() if count > 1]:
        raise SystemExit(f"[link-order] two units have the name {', '.join(twice)}")
    missing = [unit for unit in units if unit not in {row[0] for row in rows}]
    zlib = {name.unit: name.rva for _, name in sorted(tables.names().items(), reverse=True)
            if name.unit in {unit for unit, lib, _ in tables.debug_units() if lib == "zlib"}
            and END <= name.rva < LIBRARIES[0][0]} | ZLIB
    rows += [(unit, start, "zlib", "name") for unit, start in zlib.items()]
    rows += [(unit, start, lib, "lib") for start, unit, lib in LIBRARIES]
    rows += [(unit, start, "haw32m", "lib") for unit, start in tables.library_units("haw32m").items() if start is not None]
    print(f"[link-order] {len(posts)} objects end with a fence post, {len(fenced)} did in the debug map")
    print(f"[link-order] {len(missing)} objects of the debug map have no function here: {', '.join(missing)}")
    return sorted(rows, key=lambda row: row[1])


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 link-order", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true", help="replace the table")
    args = parser.parse_args(argv)
    rows = derive(Pe(VIEW))
    bases = Counter(basis for *_, basis in rows)
    print(f"[link-order] {len(rows)} units: " + ", ".join(f"{count} {basis}" for basis, count in bases.items()))
    debug = {unit for unit, *_ in tables.debug_units()}
    new = [unit for unit, _, lib, _ in rows if lib == "-" and unit not in debug]
    print(f"[link-order] only Complete has {len(new)}: {', '.join(new)}")
    if args.write:
        tsv.write(tables.LINK_ORDER, ["unit", "start", "lib", "basis"],
                  ((unit, f"{start:#x}", lib, basis) for unit, start, lib, basis in rows),
                  "Written by `homm4 link-order --write`; do not edit. A unit owns every address\n"
                  "from its start to the next start. basis: see `homm4 link-order --help`.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
