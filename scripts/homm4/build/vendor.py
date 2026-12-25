"""homm4.build.vendor - the libraries of other makers that the game was linked with and that we do not have.

    config/retail/imports/*.c, *.def   Bink and Miles: only the DLLs hold code
        --> build/link/binkw32.lib, mss32.lib       import libraries, written by LINK
    config/retail/stand-ins.tsv        SmartHeap, one object of Miles
        --> build/link/haw32m.lib, mss32.lib        cut out of the executable: STAND-INS, NOT RECONSTRUCTED

The libraries of DirectX 8.0 are the SDK's own.

A stand-in is an object with the ranges of the table: code with its relocations, data with its pointers, and the
names that other objects use. SmartHeap has 18 of them, by the Rich header; the table says where they end.

    executable   | ... | 4d98a0 | 4d98c0 | 4d9930 |  ...  | 4df7b0 runtime ...    .text
                                     |        |
                                     v        v
                 haw32m_2.obj  haw32m_3.obj  haw32m_4.obj  ...    _MemInitDefaultPool@0, _haw32m_4da0d0, ...

The makers of Bink and Miles got their import libraries from LINK, beside the DLL. So we link a DLL that has the same exports, with
empty functions, with the same LINK and at the same time:

    binkw32.c --CL--> binkw32.obj --LINK /DLL /LINK50COMPAT--+--> binkw32.lib
                                                             +--> binkw32.dll, which nobody uses

The library of Bink 1.0p proves it, which was published with the source of Jedi Outcast: a DLL with its 83 names gives that file, all
58,414 bytes. Each import is an object in the old form there, not only a name, and the Rich header of our executable counts such
objects, 22 of LINK 6.00.8447: 2 + 13 of Bink, 2 + 4 of Miles, and one more import of Miles that was dropped.
"""
from __future__ import annotations

import shutil
import struct
from bisect import bisect_left
from collections import defaultdict
from functools import cache
from itertools import groupby
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.core import coff, tables, tsv, wine
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import SPEC, directx, find_ci, toolchain

IMPORTS = tables.RETAIL / "imports"
#: DLL -> the time when its maker linked it. LINK writes it into the library.
DLLS = {"binkw32.dll": 957406694, "mss32.dll": 1003272951}
STAND_INS = tables.RETAIL / "stand-ins.tsv"
FLAGS = {".text": 0x60500020, ".rdata": 0x40400040, ".data": 0xC0400040, ".bss": 0xC0400080}
ALIGNMENT, ALIGN_4 = 0xF00000, 0x300000        # flags of a section
#: Library -> what dropped functions of a stand-in named, which LINK met and dropped with them. In KERNEL32's import table two names
#: are missing in front of FindClose that only the libraries can have brought: HeapReAlloc is one, since the runtime names it too late.
#: Of the other only the number is known, the name is chosen (docs/cleanup/levers.md).
DROPPED = {"haw32m": ("HeapReAlloc", "HeapSize")}
#: A function of a stand-in that LINK folded into an equal one -> its library and object, and the one that stayed. SmartHeap's operator
#: delete stood beside operator new, so LINK took that object when the game named it, and that of `free` later. Ours is an alias.
FOLDED = {"??3@YAXPAX@Z": ("haw32m", "2", "_free")}


def identity(compiler: tuple[int, int] | None) -> list[coff.Symbol]:
    return [coff.Symbol("@comp.id", compiler[0] << 16 | compiler[1], -1, 0, coff.STATIC)] if compiler else []


def import_library(dll: str, folder: Path) -> Path:
    """The library that LINK writes beside a DLL with the exports of the maker's."""
    stem, folder = dll.partition(".")[0], folder / "imports"
    folder.mkdir(parents=True, exist_ok=True)
    source, names, made = IMPORTS / f"{stem}.c", IMPORTS / f"{stem}.def", folder / f"{stem}.lib"
    wine.tool("cl.exe", ["/c", "/Zl", f"/Fo{stem}.obj", wine.windows(source)], folder / f"{stem}.obj")
    wine.tool("link.exe", ["/dll", "/noentry", "/link50compat", *([f"/def:{wine.windows(names)}"] if names.exists() else []),
                           f"/out:{dll}", f"/implib:{stem}.lib", f"{stem}.obj"], made, clock=DLLS[dll])
    return made


@cache
def public_names() -> dict[int, list[str]]:
    """Address -> the names that other objects use for it, as the compiler writes them."""
    found = defaultdict(list)
    for row in tsv.read(model.OUTPUT):
        if row["name"][:1] in "_?@" and "$" not in row["name"][-9:] and (row["scope"] == "-" or row["name"].startswith("__imp_")):
            found[int(row["rva"], 16)].append(row["name"])
    return found


def imported(library: Path) -> dict[str, str]:
    """EnterCriticalSection, _EnterCriticalSection@4 -> __imp__EnterCriticalSection@4: a DLL exports either name."""
    return {short: name for name in coff.public_names(library) if name.startswith("__imp__")
            for short in (name[6:], name[7:].partition("@")[0])}


@cache
def system_imports() -> dict[str, str]:
    folder = toolchain(SPEC["toolchain"]["default"]) / "lib"
    return imported(find_ci(folder, "KERNEL32.LIB")) | imported(find_ci(folder, "USER32.LIB"))


class Range(NamedTuple):
    """A row of stand-ins.tsv: a piece of a section of one object of a library."""
    object: str
    section: str
    start: int
    end: int
    compiler: tuple[int, int] | None

    def __contains__(self, rva: int) -> bool:
        return self.start <= rva < self.end


@cache
def stand_ins() -> dict[str, list[Range]]:
    """Library -> its ranges, object by object in the order in which LINK loaded them."""
    found = defaultdict(list)
    for row in tsv.read(STAND_INS):
        compiler = None if row["compiler"] == "-" else tuple(map(int, row["compiler"].split("/")))
        found[row["library"]].append(Range(row["object"], row["section"], int(row["start"], 16), int(row["end"], 16), compiler))
    return found


def cut_out() -> dict[str, list[tuple[int, int]]]:
    """Section -> the ranges of the executable that are stand-ins in ours: nothing there is recovered, so no figure may count them."""
    found = defaultdict(list)
    for part in (part for parts in stand_ins().values() for part in parts):
        if part.section not in (".bss", "common"):
            found[part.section].append((part.start, part.end))
    return found


def references(image: Pe, parts: list[Range]) -> dict[Range, list[list[tuple[int, int, int]]]]:
    """Range of a library -> for each function in it, or for all its data, what it refers to: (place, kind of relocation, address)."""
    functions, fields = {function.rva: function for function in tables.functions()}, tables.relocs()
    found = defaultdict(list)
    for part in parts:
        if part.section == ".text":
            starts = sorted(functions.keys() & range(part.start, part.end))
            for rva, end in zip(starts, [*starts[1:], part.end]):       # up to the next one: its switch tables hold addresses, too
                code = image.read(rva, functions[rva].code)
                sites = [(site, coff.DIR32, image.dword(site) - image.base)
                         for site in fields[bisect_left(fields, rva):bisect_left(fields, end)]]
                for at in range(len(code) - 4):
                    jump = 1 if code[at] in (0xE8, 0xE9) else 2 if code[at] == 0x0F and code[at + 1] & 0xF0 == 0x80 else 0
                    if jump and at + jump + 4 <= len(code):
                        to = rva + at + jump + 4 + struct.unpack_from("<i", code, at + jump)[0]
                        if to in functions and to not in part:
                            sites.append((rva + at + jump, coff.REL32, to))
                found[part].append(sorted(sites))
        elif part.section not in (".bss", "common"):
            found[part].append([(at, coff.DIR32, to) for at in range(-(-part.start // 4) * 4, part.end - 3, 4)
                                if (to := image.dword(at) - image.base) in functions or any(to in other for other in parts)])
    return found


def stand_in(library: str, imports: dict[str, str]) -> list[bytes]:
    """The objects of a library, made from ranges of the executable."""
    image, parts = Pe(VIEW), stand_ins()[library]
    refers, slots, functions = references(image, parts), image.imports(), {function.rva for function in tables.functions()}
    home = {to: part for sites in refers.values() for group in sites for _, _, to in group for part in parts if to in part}
    asked = {to for part, sites in refers.items() for group in sites for _, _, to in group
             if to in home and home[to].object != part.object}

    def name(rva: int) -> str:
        """What other objects call an address."""
        if rva in slots:
            return imports.get(slots[rva][1]) or system_imports()[slots[rva][1]]
        if public_names()[rva]:
            return public_names()[rva][0]
        if rva in home:
            return f"_{library}_{rva:x}"
        raise SystemExit(f"[link] {STAND_INS}: {library} refers to {rva:#x}, which has no name")

    made = []
    for _, group in groupby(parts, key=lambda part: part.object):
        own = list(group)
        ranges = [part for part in own if part.section != "common"]
        commons = {part: coff.Symbol(name(part.start), part.end - part.start, 0, 0, coff.EXTERNAL)
                   for part in reversed(own) if part.section == "common"}           # LINK gives the last one the first place
        sections, anchors, symbols, outside = [], {}, [], {}
        for number, part in enumerate(ranges, 1):
            flags = FLAGS[part.section] if part.start % 8 == 0 else FLAGS[part.section] & ~ALIGNMENT | ALIGN_4
            sections.append(coff.Section(part.section, flags, b"" if part.section == ".bss" else image.read(part.start, part.end - part.start),
                                         part.end - part.start))
            anchors[part] = coff.Symbol(part.section, 0, number, 0, coff.STATIC, bytes(18))
            kind = coff.FUNCTION_TYPE if part.section == ".text" else 0
            symbols += [coff.Symbol(text, rva - part.start, number, kind, coff.EXTERNAL)
                        for rva in sorted({*public_names(), *asked} & {*range(part.start, part.end)})
                        for text in [text for text in public_names()[rva] if text not in FOLDED] or [name(rva)]]
        for section, part in zip(sections, ranges):
            data = bytearray(section.data)
            for sites in refers[part]:
                # A C compiler lists the names that a function brings in from behind, and LINK loads what they need in that order.
                new = dict.fromkeys(to for _, _, to in sites if to not in outside and not any(to in mine for mine in own))
                outside |= {to: coff.Symbol(name(to), 0, 0, 0, coff.EXTERNAL)
                            for to in (reversed(new) if part.section == ".text" else new)}
                for site, kind, to in sites:
                    place = next((mine for mine in own if to in mine), None)
                    symbol = outside[to] if place is None else commons.get(place) or anchors[place]
                    struct.pack_into("<I", data, site - part.start, to - place.start if place else 0)
                    section.relocations.append(coff.Relocation(site - part.start, symbol, kind))
            section.data = bytes(data)
        made.append(coff.Coff(sections, [*(symbol for alias, (*place, kept) in FOLDED.items() if place == [library, own[0].object]
                                           for symbol in (coff.Symbol(kept, 0, 0, 0, coff.EXTERNAL),
                                                          coff.Symbol(alias, 0, 0, 0, coff.WEAK, struct.pack("<II10x", 0, coff.ALIAS)))),
                                         *identity(own[0].compiler), *anchors.values(), *symbols, *commons.values(), *outside.values()]))
    made[-1].symbols += [coff.Symbol(system_imports()[name], 0, 0, 0, coff.EXTERNAL) for name in DROPPED.get(library, ())]
    return [one.write() for one in made]


def libraries(folder: Path) -> dict[str, int]:
    """Write every library into `folder`; name -> how many of its bytes are the original's own."""
    imports, own = {dll.partition(".")[0]: import_library(dll, folder) for dll in DLLS}, {}
    symbols = {short: name for library in imports.values() for short, name in imported(library).items()}
    for library, made in imports.items():
        shutil.copyfile(made, folder / f"{library}.lib")
    for library, parts in stand_ins().items():
        own[library] = sum(part.end - part.start for part in parts if part.section not in (".bss", "common"))
        objects = {f"{library}_{number}.obj": data for number, data in enumerate(stand_in(library, symbols), 1)}
        for file, data in objects.items():
            (folder / file).write_bytes(data)
        both = [wine.windows(imports[library])] if library in imports else []
        wine.tool("lib.exe", [f"/out:{library}.lib", *both, *objects], folder / f"{library}.lib")
    return {library: own.get(library, 0) for library in (*imports, *own)}


def places() -> list[Path]:
    """Where the finished libraries stand: the SDK's folder in front of Visual C++'s, as its dxsetenv.bat sets it."""
    return [directx() / "lib", toolchain(SPEC["toolchain"]["default"]) / "lib"]


def folders() -> str:
    """LIB, as LINK reads it."""
    return ";".join(map(wine.windows, places()))


def command(names: tuple[str, ...], made: set[str]) -> list[str]:
    """The libraries on LINK's line: those that this module writes, and the others as their files are called."""
    found = {}
    for folder in reversed(places()):
        found |= {file.name.lower(): file.name for file in folder.iterdir()}
    return [f"{name}.lib" if name in made else found[f"{name}.lib"] for name in names]
