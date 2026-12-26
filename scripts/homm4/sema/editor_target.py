"""homm4.sema.editor_target - functions that LINK dropped from the game, against the campaign editor, which kept some of them.

    homm4 second-target --editor UNIT...            the pairs of these units in config/retail/editor-pairs.tsv, compiled and compared
    homm4 second-target --editor --find UNIT...     and which other functions without an address in Complete the editor has, too
    homm4 second-target --editor --order UNIT...    which of our functions stand in another place there: homm4.sema.editor_order

campaign_editor.exe of Complete was linked four days before the game, from the same source and by the same compiler. It calls functions
that nobody calls in the game, so it is the only program that shows their code:

    source --+-- the game's flags ----------------------> object --> heroes4.exe           `homm4 build`
             +-- /Gr, without the precompiled header ---> object --> campaign_editor.exe   this command

homm4.build.fastcall makes these objects. With /Gr a function that is no member takes its first two arguments in ECX
and EDX. Without the precompiled header the variables of a unit's own lie in another order, and that can be seen in the code: of two
16-bit variables side by side the compiler loads the one whose place is divisible by 4 with 32 bits.

A pair is the same when every byte outside of the fields is, and when no field contradicts another one: a symbol that stands at two
places of the editor is no single symbol. A row of the table names our function as the game's object has it, and where the editor has
it. `--find` prints such rows for code with at least ANCHOR bytes outside of the fields; shorter code is alike by chance.

Evidence only, as in homm4.sema.second_target. Needs `homm4 init --editor-exe FILE`.
"""
from __future__ import annotations

import re
from collections import Counter, defaultdict
from functools import cache

from homm4 import model
from homm4.build.fastcall import ANCHOR, ROW, Function, compile_unit, functions
from homm4.core import coff, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT

PROGRAM = ROOT / ROW["path"]
PAIRS = ROOT / "config/retail/editor-pairs.tsv"


@cache
def program() -> Pe:
    if not PROGRAM.is_file():
        raise SystemExit(f"[second-target] {ROW['name']} is missing: homm4 init {ROW['option']} FILE")
    return Pe(PROGRAM)


@cache
def text() -> bytes:
    return program().read(program().text.rva, program().text.stored)


def difference(ours: Function, there: int) -> str | None:
    """What differs from the editor's function at this RVA, its fields left out."""
    theirs = bytearray(program().read(there, len(ours.code) + 1))
    for at, *_ in ours.fields:
        theirs[at:at + 4] = bytes(4)
    for at, (one, other) in enumerate(zip(ours.code, theirs)):
        if one != other:
            return f"code at +{at:#x}"
    return None if theirs[len(ours.code):] in (b"\x90", b"\xCC", b"") or not (there + len(ours.code)) % 16 else "longer there"


def places(ours: Function, there: int) -> list[tuple[str, int]]:
    """Each symbol of the function, and where the editor has it."""
    image, found = program(), []
    for at, kind, name, addend in ours.fields:
        value = int.from_bytes(image.read(there + at, 4), "little")
        rva = there + at + 4 + int.from_bytes(image.read(there + at, 4), "little", signed=True) if kind == coff.REL32 else value - image.base
        found.append((name, (rva - addend) & 0xFFFFFFFF))
    return found


def pattern(ours: Function) -> bytes:
    """The code as a regular expression, with anything in its fields."""
    found, last = b"", 0
    for at, *_ in ours.fields:
        found += re.escape(ours.code[last:at]) + b"[\\s\\S]{4}"
        last = at + 4
    return found + re.escape(ours.code[last:])


def standing(ours: Function) -> list[int]:
    """Where the editor has this code."""
    if ours.fixed < ANCHOR:
        return []
    start = program().text.rva
    return [start + hit.start() for hit in re.finditer(pattern(ours), text())
            if not (start + hit.start()) % 16 and difference(ours, start + hit.start()) is None]


def compare(unit: str, ours: dict[str, Function], pairs: list[dict[str, str]]) -> list[tuple[int, str, str]]:
    """(address, function, what differs) of the pairs that are not the same."""
    found, seen = [], defaultdict(set)
    for row in pairs:
        there = int(row["there"], 16)
        function = ours.get(row["name"])
        what = "our object does not have it" if function is None else difference(function, there)
        if what:
            found.append((there, row["name"], what))
            continue
        for name, rva in places(function, there):
            seen[name].add((rva, there, row["name"]))
    for name, everywhere in seen.items():
        # A text or a jump table is no symbol of the unit's own: the linker keeps one or several.
        if len({rva for rva, *_ in everywhere}) > 1 and not name.startswith(("??_C@", "$", "__real@")):
            _, there, function = max(everywhere, key=lambda one: one[1])
            found.append((there, function, f"{name} leads to {', '.join(f'{rva + program().base:#x}' for rva in sorted({r for r, *_ in everywhere}))}"))
    return sorted(found)


def news(unit: str, ours: dict[str, Function], known: set[str]) -> list[tuple[str, int, str]]:
    """Rows for the table: what has no address in Complete, is the only function of the unit with its code, and stands at one place of the
    editor. An initializer has no name but a number."""
    names, alike = model.Names(unit, Pe(VIEW)), Counter(function.shape for function in ours.values())
    return [(unit, there[0], name) for name, function in ours.items()
            if name not in known and not name.startswith("_$") and names.address(name) is None and alike[function.shape] == 1
            and len(there := standing(function)) == 1]


def show(unit: str, find: bool) -> None:
    pairs = [row for row in tsv.read(PAIRS) if row["unit"] == unit]
    ours = functions(compile_unit(unit))
    different = compare(unit, ours, pairs)
    equal = {row["name"] for row in pairs} - {name for _, name, _ in different}
    print(f"[second-target] {unit}: {len(equal)} of {len(pairs)} functions that the game does not have are the editor's, "
          f"{sum(len(ours[name].code) for name in equal):,} bytes")
    for there, name, what in different:
        print(f"  {there + program().base:#x}  {name}: {what}")
    for _, there, name in news(unit, ours, {row["name"] for row in pairs}) if find else []:
        print(f"{unit}\t{there:#x}\t{name}")
