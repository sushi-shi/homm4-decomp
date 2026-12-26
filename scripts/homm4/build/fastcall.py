"""homm4.build.fastcall - our units compiled as the campaign editor and the games 1.0 and 1.1 were: /Gr, without the precompiled header.

    source --> cl, flags_more and flags_less of [inputs.editor-3_0] in config/project.toml --> build/second-target/editor/UNIT.obj
           --> functions(), under the names that the game's object has for them

Read by homm4.build.older (1.0 and 1.1) and homm4.sema.editor_target (the editor). Evidence only: nothing here is scored.
"""
from __future__ import annotations

import re
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.compile import cc
from homm4.core import coff
from homm4.core.project import ROOT, SPEC

ROW = SPEC["inputs"]["editor-3_0"]
OBJECTS = ROOT / "build/second-target/editor"
#: Code with fewer bytes outside of its fields is alike by chance.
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
