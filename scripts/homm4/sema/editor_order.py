"""homm4.sema.editor_order - in which order the campaign editor has the functions of a unit, and which of ours stand elsewhere.

    homm4 second-target --editor --order UNIT...

The editor compiled about a hundred units of the game itself, from the same headers. LINK keeps an inline function or a member of a
template from the first object that has it, and in front of a unit of the editor other units stand than in the game. So the editor
shows places that Complete does not. What they say about includes and definitions: docs/matching/README.md, "Where the bodies of a
template stand" and "What the order of code and data says".

    config/retail/editor-units.tsv: from where to where --> which of our functions can stand at each place --> the longest chain
    that is in our order --> what is left stands elsewhere with us

Many functions have the same code. A name falls when a field contradicts it: the table of virtual functions belongs to another class
(the type information in front of it says which), a text is another one, or a call leads to a function that cannot be the one it names.
Whose a destructor is, the tables that hold it say. Where several names are left, any that fits the order will do, so a function is
only reported when none of them fits.

    column    meaning
    editor    the function in front of it and the one behind it there, both in our order
    ours      the function in front of it in our object

A function shorter than SHORT bytes outside of its fields is left out: it is alike by chance.
"""
from __future__ import annotations

import re
import struct
from bisect import bisect_left
from functools import cache
from pathlib import Path

from homm4.build.fastcall import Function, game_name
from homm4.core import coff, tsv
from homm4.core.project import ROOT
from homm4.sema import editor_target
from homm4.sema.editor_target import program

UNITS = ROOT / "config/retail/editor-units.tsv"
SHORT = 12
FILE = re.compile(r"\?A0x[0-9a-f]+@|\?%[^@]*@")     # of an unnamed namespace


def texts(path: Path) -> dict[str, bytes]:
    """The texts of an object, by their symbol."""
    object_ = coff.Coff.read(path)
    return {symbol.name: object_.sections[symbol.section - 1].data[symbol.value:].split(b"\0")[0] for symbol in object_.symbols
            if symbol.section > 0 and symbol.name.startswith(("??_C@", "$SG"))}


def zero_ended(rva: int) -> bytes:
    return program().read(rva, 512).split(b"\0")[0]


def pointer(rva: int) -> int:
    """The RVA to which the editor has a pointer here; 0 for anything else."""
    value = int.from_bytes(program().read(rva, 4), "little") - program().base
    return value if any(section.rva <= value < section.rva + section.stored for section in program().sections) else 0


def class_of(table: int) -> str:
    """The class of a table of virtual functions: its type information hangs in front of it. Empty if there is none."""
    kind = (locator := pointer(table - 4)) and pointer(locator + 12)
    name = zero_ended(kind + 8).decode("latin-1") if kind else ""
    return FILE.sub("?", name[4:]) if name.startswith(".?A") else ""


@cache
def destroyed() -> dict[int, set[str]]:
    """The classes in whose table of virtual functions each place stands first. Where that is a `??_G`, it is of one of these."""
    data, found = program().section(".rdata"), {}
    code, base = program().text, program().base
    words = struct.unpack(f"<{data.stored // 4}I", program().read(data.rva, data.stored // 4 * 4))
    for number, word in enumerate(words):
        if code.rva <= word - base < code.end and (name := class_of(data.rva + 4 * number)):
            found.setdefault(word - base, set()).add(name)
    return found


def contradicts(name: str, rva: int, words: dict[str, bytes], ours: dict[str, Function], can: dict[int, set[str]]) -> bool:
    """Whether this symbol cannot stand at this place of the editor."""
    if name.startswith("??_7") and "@@6B" in name:
        return (there := class_of(rva)) != "" and there != FILE.sub("?", name[4:name.index("@@6B")]) + "@@"
    if name in words:
        return zero_ended(rva) != words[name]
    if (name := game_name(name)) in ours:
        return name not in can[rva] if rva in can else editor_target.difference(ours[name], rva) is not None
    return False


def candidates(ours: dict[str, Function], words: dict[str, bytes], start: int, end: int) -> dict[int, set[str]]:
    """Which of our functions can stand at each place of the unit."""
    code, found = program().read(start, end - start), {}
    for name, function in ours.items():
        if function.fixed < SHORT or name.startswith("_$E"):
            continue
        for hit in re.finditer(editor_target.pattern(function), code):
            there = start + hit.start()
            if not there % 16 and editor_target.difference(function, there) is None:
                found.setdefault(there, set()).add(name)
    behind = 0                                      # a place inside of a longer function is none
    for there in sorted(found):
        if there < behind:
            del found[there]
        else:
            behind = there + max(len(ours[name].code) for name in found[there])
    while True:
        fallen = 0
        for there, names in found.items():
            left = {name for name in names if not any(contradicts(symbol, rva, words, ours, found)
                                                      for symbol, rva in editor_target.places(ours[name], there))}
            if of := {name for name in left if name.startswith("??_G") and FILE.sub("?", name[4:].partition("UAEPAXI")[0])
                      in destroyed().get(there, ())}:
                left = of
            if left and left != names:
                found[there], fallen = left, fallen + len(names - left)
        if not fallen:
            return found


def chain(choices: list[list[int]]) -> dict[int, int]:
    """The longest rising chain that takes at most one number from each list: which it takes."""
    ends, last, before = [], [], {}
    for index, numbers in enumerate(choices):
        for at, number in sorted(((bisect_left(ends, number), number) for number in numbers), reverse=True):
            if at == len(ends):
                ends.append(number)
                last.append((index, number))
            elif number < ends[at]:
                ends[at], last[at] = number, (index, number)
            else:
                continue
            before[index, number] = last[at - 1] if at else None
    taken, one = {}, last[-1] if last else None
    while one:
        taken[one[0]] = one[1]
        one = before[one]
    return taken


def show(unit: str) -> None:
    row = next((row for row in tsv.read(UNITS) if row["unit"] == unit), None)
    if row is None:
        print(f"[second-target] {unit}: the editor does not have it, says {UNITS.relative_to(ROOT)}")
        return
    path = editor_target.compile_unit(unit)
    ours = editor_target.functions(path)
    order = list(ours)
    number = {name: index for index, name in enumerate(order)}
    found = sorted(candidates(ours, texts(path), int(row["start"], 16), int(row["end"], 16)).items())
    taken = chain([[number[name] for name in names] for _, names in found])
    print(f"[second-target] {unit}: {len(found)} of our functions stand in the editor, {len(found) - len(taken)} in another place")
    for index, (there, names) in enumerate(found):
        if index in taken:
            continue
        front = next((order[taken[at]] for at in range(index - 1, -1, -1) if at in taken), "the first")
        behind = next((order[taken[at]] for at in range(index + 1, len(found)) if at in taken), "the last")
        name, *others = sorted(names, key=number.__getitem__)
        print(f"  {there + program().base:#x}  {name}" + (f"  or {len(others)} more with the same code" if others else ""))
        print(f"      ours    behind {order[number[name] - 1] if number[name] else 'nothing'}")
        print(f"      editor  behind {front}\n              before {behind}")
