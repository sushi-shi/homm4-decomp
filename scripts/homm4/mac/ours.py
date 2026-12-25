"""homm4.mac.ours - the functions of our source with all their calls, from the debug objects.

    build/debug/UNIT.obj, of here or of the main checkout --> functions by name, with events as homm4.mac.program has them

A debug build copies no function into its caller, so an event `call NAME` stands for every helper that a source calls, inline ones too.
A function that several units hold is taken from the first in the order of the link, as the linker does it.
"""
from __future__ import annotations

import pickle
import re
import struct
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field
from functools import cache
from pathlib import Path

import capstone

from homm4.build import debug_link
from homm4.core import coff, tables
from homm4.core.project import ROOT
from homm4.mac.program import Event
from homm4.sema import brief

CACHE = ROOT / "build/mac/ours.pickle"
#: What the debug build calls by itself.
OWN = {"__chkesp", "__except_list", "__EH_prolog", "__assert"}
NUMBER = re.compile(r"(?<![\w.])(-?)(0x[0-9a-f]+|\d+)\b")
FIELD = re.compile(r"\[e(?!bp|sp)\w\w(?: \+ (0x[0-9a-f]+|\d+))?\]")
SLOT = re.compile(r"dword ptr \[e\w\w(?: \+ (0x[0-9a-f]+|\d+))?\]$")
#: access and cv of a thunk with a fixed offset (W7AE), or of one with the offset of a virtual base ($4...)
THUNK = re.compile(r"@@(?:[GOW](?:[0-9]|[A-P]+@)|\$[0-5][A-P0-9]+@?[A-P0-9]+@)[AB]E")


@dataclass
class Function:
    name: str
    unit: str
    kind: str           # ordinary, static, inline, init
    place: int          # its place in the object
    size: int
    events: list[Event] = field(default_factory=list)
    numbers: Counter[int] = field(default_factory=Counter)
    fields: Counter[int] = field(default_factory=Counter)


@dataclass
class Source:
    functions: dict[str, Function]
    #: name of a virtual table -> its offset in the class, the names of its functions
    tables: dict[str, tuple[int, list[str]]]
    order: list[str]    # the units
    library: frozenset[str] = frozenset()       # what lies in namespace std, also of what is only called


def literal(object_: coff.Coff, symbol: coff.Symbol) -> str | None:
    """The text that a string constant holds."""
    if not symbol.name.startswith(("??_C@", "$SG")) or symbol.section <= 0:
        return None
    data = object_.sections[symbol.section - 1].data
    end = data.find(b"\0", symbol.value)
    return data[symbol.value:end].decode("latin-1") if end > symbol.value else ""


def events(code: bytes, fixups: list[coff.Relocation], base: int, object_: coff.Coff, function: Function) -> None:
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    places = {fixup.offset - base: fixup for fixup in fixups}
    for at, size, step, operands in decoder.disasm_lite(code, 0):
        fixup = next((places[here] for here in range(at + 1, at + size) if here in places), None)
        if step == "call":
            if fixup is None:
                if slot := SLOT.match(operands):
                    function.events.append(Event("virtual", int(slot[1] or "0", 0) // 4, at))
            elif fixup.symbol.name.startswith("__imp_"):
                function.events.append(Event("import", fixup.symbol.name, at))
            elif fixup.symbol.name not in OWN:
                function.events.append(Event("call", fixup.symbol.name, at))
            continue
        if step == "jmp" and fixup is not None and fixup.kind == coff.REL32:
            function.events.append(Event("call", fixup.symbol.name, at))
            continue
        if fixup is not None:
            if fixup.kind == coff.DIR32 and not fixup.symbol.name.startswith("__ehhandler"):
                text = literal(object_, fixup.symbol)
                function.events.append(Event("data", fixup.symbol.name, at) if text is None else Event("text", text, at))
            continue
        if found := FIELD.search(operands):
            function.fields[int(found[1] or "0", 0)] += 1
        elif "[" not in operands or "," in operands and "[" not in operands.split(", ")[-1]:
            for sign, digits in NUMBER.findall(operands.split(", ")[-1]):
                if step[0] != "j":
                    value = int(digits, 0)
                    function.numbers[-value if sign else value - (1 << 32) if value >> 31 else value] += 1


def read(unit: str, path: str) -> tuple[list[Function], dict[str, tuple[int, list[str]]]]:
    """The functions of an object and the virtual tables that it holds."""
    object_, found, inside = coff.Coff.read(Path(path)), [], {}
    for symbol in object_.symbols:
        inside.setdefault(symbol.section, []).append(symbol)
    virtual = {}
    for number, section in enumerate(object_.sections, 1):
        if section.name == ".text":
            own = next(symbol for symbol in inside[number] if symbol.name == section.name and symbol.aux)
            any_copy = section.flags & coff.COMDAT and own.aux[14] == 2
            starts = sorted((symbol for symbol in inside[number] if symbol.type == coff.FUNCTION_TYPE and symbol.name != section.name
                             and symbol.storage in (coff.EXTERNAL, coff.STATIC, coff.LABEL)), key=lambda symbol: symbol.value)
            for symbol, end in zip(starts, [*(other.value for other in starts[1:]), section.size]):
                kind = ("inline" if any_copy else "init" if symbol.name.startswith("_$E")
                        else "static" if symbol.storage == coff.STATIC else "ordinary")
                function = Function(symbol.name, unit, kind, len(found), end - symbol.value)
                events(section.data[symbol.value:end], [fixup for fixup in section.relocations if symbol.value <= fixup.offset < end],
                       symbol.value, object_, function)
                found.append(function)
        else:
            for symbol in inside.get(number, ()):
                if symbol.name.startswith("??_7") and symbol.storage in (coff.EXTERNAL, coff.STATIC):
                    fixups = {fixup.offset - symbol.value: fixup.symbol for fixup in section.relocations}
                    offset, record = 0, fixups.get(-4)
                    if record is not None and record.section > 0:
                        offset, = struct.unpack_from("<I", object_.sections[record.section - 1].data, record.value + 4)
                    names = []
                    while 4 * len(names) in fixups and not fixups[4 * len(names)].name.startswith("??_R4"):
                        names.append(fixups[4 * len(names)].name)
                    virtual[symbol.name] = offset, names
    return found, virtual


def without_thunks(result: Source) -> None:
    """A table of a second base holds thunks, which move `this` and jump to the function. They are no functions of the source."""
    thunks = {name: function.events[0].what for name, function in result.functions.items()
              if THUNK.search(name) and [event.kind for event in function.events] == ["call"]}
    for name in thunks:
        del result.functions[name]
    for _, names in result.tables.values():
        names[:] = [thunks.get(name, name) for name in names]


@cache
def source() -> Source:
    chosen = {choice.unit: choice for choice in debug_link.choose()}
    order = [row.unit for row in tables.link_order() if row.unit in chosen]
    order += [unit for unit in chosen if unit not in order]
    stamp = [(Path(__file__).stat().st_mtime_ns, unit, chosen[unit].path, chosen[unit].stamp) for unit in order]
    if CACHE.is_file():
        with CACHE.open("rb") as file:
            if pickle.load(file) == stamp:
                return pickle.load(file)
    print(f"[mac] reading {len(order)} debug objects", flush=True)
    result = Source({}, {}, order)
    with ProcessPoolExecutor(6) as pool:
        for functions, virtual in pool.map(read, order, [chosen[unit].path for unit in order], chunksize=8):
            for function in functions:
                result.functions.setdefault(function.name if function.kind != "init" else f"{function.unit}:{function.name}", function)
            for name, table in virtual.items():
                result.tables.setdefault(name, table)
    without_thunks(result)
    names = result.functions.keys() | {event.what for function in result.functions.values() for event in function.events if event.kind == "call"}
    text = brief.undecorated(sorted(name for name in names if name.startswith("?")))
    result.library = frozenset(name for name, spelled in text.items() if spelled.startswith("std::"))
    CACHE.parent.mkdir(parents=True, exist_ok=True)
    with CACHE.open("wb") as file:
        pickle.dump(stamp, file)
        pickle.dump(result, file)
    return result
