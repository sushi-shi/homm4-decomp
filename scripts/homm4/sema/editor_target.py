"""homm4.sema.editor_target - functions that LINK dropped from the game, against the campaign editor, which kept some of them.

    homm4 second-target --editor UNIT...            the pairs of these units in config/retail/editor-pairs.tsv, compiled and compared
    homm4 second-target --editor --find UNIT...     and which other functions without an address in Complete the editor has, too
    homm4 second-target --editor --order UNIT...    which of our functions stand in another place there: homm4.sema.editor_order

campaign_editor.exe of Complete was linked four days before the game, from the same source and by the same compiler. It calls functions
that nobody calls in the game, so it is the only program that shows their code:

    source --+-- the game's flags ----------------------> object --> heroes4.exe           `homm4 build`
             +-- /Gr, without the precompiled header ---> object --> campaign_editor.exe   this command

[inputs.editor-3_0] in config/project.toml names the flags. With /Gr a function that is no member takes its first two arguments in ECX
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
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.compile import cc
from homm4.core import coff, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC

ROW = SPEC["inputs"]["editor-3_0"]
PROGRAM = ROOT / ROW["path"]
PAIRS = ROOT / "config/retail/editor-pairs.tsv"
OBJECTS = ROOT / "build/second-target/editor"
ANCHOR = 24
#: `__fastcall` where the game's flags give `__cdecl`: a function or operator, a static member of any access, a pointer to a function.
FASTCALL = re.compile(r"(@@[YCKS]|^\?\?\w{1,2}@Y|P6)I")


class Function(NamedTuple):
    """A function of our object."""
    name: str                               # as the game's object has it
    code: bytes                             # its fields are zero
    fields: tuple[tuple[int, int, str, int], ...]   # offset, kind, symbol, addend

    @property
    def fixed(self) -> int:
        return len(self.code) - 4 * len(self.fields)

    @property
    def shape(self) -> tuple[bytes, tuple[tuple[int, int], ...]]:
        return self.code, tuple(field[:2] for field in self.fields)


def flags_of(unit: str) -> list[str]:
    return [flag for flag in cc.flags_of(unit) if not flag.startswith(tuple(ROW["flags_less"]))] + ROW["flags_more"]


def compile_unit(unit: str) -> Path:
    """Our object of the unit with the editor's flags, up to date."""
    out, flags = OBJECTS / f"{unit}.obj", flags_of(unit)
    record, now = out.with_suffix(".obj.key"), cc.wanted(unit, flags)
    if not (out.is_file() and record.is_file() and record.read_text() == now):
        out.parent.mkdir(parents=True, exist_ok=True)
        record.unlink(missing_ok=True)
        cc.compile_to(out, unit, flags)
        record.write_text(now)
    return out


def game_name(name: str) -> str:
    """The name that the game's object has for it."""
    return model.plain(FASTCALL.sub(r"\1A", name))


def functions(path: Path) -> dict[str, Function]:
    """The functions of an object in its order, under the names of the game's object."""
    found, object_ = {}, coff.Coff.read(path)
    inside = defaultdict(list)
    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.type == coff.FUNCTION_TYPE:
            inside[symbol.section].append(symbol)
    for number, symbols in sorted(inside.items()):
        section = object_.sections[number - 1]
        symbols.sort(key=lambda symbol: symbol.value)
        for symbol, end in zip(symbols, [*(other.value for other in symbols[1:]), section.size]):
            code, fields = bytearray(section.data[symbol.value:end]), []
            for fixup in section.relocations:
                if symbol.value <= fixup.offset < end:
                    at = fixup.offset - symbol.value
                    fields.append((at, fixup.kind, fixup.symbol.name, int.from_bytes(code[at:at + 4], "little", signed=True)))
                    code[at:at + 4] = bytes(4)
            while code and code[-1] in (0x90, 0xCC):        # the linker's or the compiler's filling
                code.pop()
            name = game_name(symbol.name)
            found[name] = Function(name, bytes(code), tuple(fields))
    return found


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
