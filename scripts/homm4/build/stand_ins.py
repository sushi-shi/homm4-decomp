"""homm4.build.stand_ins - objects of the vendors' libraries that are cut out of the executable.

    config/retail/stand-ins.tsv     which ranges, object by object
    config/retail/smartheap.tsv     the functions of SmartHeap, also those that LINK dropped
    the executable                  --> the objects of haw32m.lib, mss32.lib: STAND-INS, NOT RECONSTRUCTED

A stand-in is an object with the ranges of the table: code with its relocations, data with its pointers, and the names that other
objects use:

    executable   | ... | 4d98a0 new | 4d98c0 |  ...  | 4dbd90 free | ... | 4df7b0 runtime ...     .text
                              |          |                  |     \
                              v          v                  v      `--> operator delete, which LINK folded into it
                       shnew.obj     defpool.obj     shmalloc.obj

`homm4 link` takes both libraries from our source (homm4.build.rebuilt) and from here only the ranges of the table. The rest holds for
`homm4 clean` alone, which still writes how to cut out all of both.

Each function has a section of its own, as a compiler makes them that packs functions (/Gy). LINK folds only such sections, and the
Polish 3.0 kept the other copy of operator delete. It also drops them one by one, and the program lacks what nothing reaches. But
each function that LINK meets has a part in the choice among equal ones, by its size and its number of relocations. So the dropped
ones stand between the others as PLACEHOLDERS, with this length and this number and without code:

    heap.obj    | .text MemPoolShrink | .text ... | .text dropped: cc cc cc ... | .data | .bss |

SmartHeap's sections have no checksum, as in the older library of the maker. In the program it shows: `ret` alone stands there as
0x4dda40, although the game has the same function in the same size (0xf600), and LINK compares the checksums before the bytes.
"""
from __future__ import annotations

import struct
from bisect import bisect_left
from collections import defaultdict
from functools import cache
from itertools import groupby
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.core import coff, placeholders, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import SPEC, find_ci, toolchain

#: The symbol with the number of the compiler that wrote an object.
COMPILER = "@comp.id"
FLAGS = {".text": 0x60500020, ".rdata": 0x40400040, ".data": 0xC0400040, ".bss": 0xC0400080}
ALIGNMENT, ALIGN_4 = 0xF00000, 0x300000        # flags of a section

#: A function of SmartHeap that LINK folded into an equal one -> the one that stayed. Ours is a copy of that.
FOLDED = {"??3@YAXPAX@Z": "_free"}



@cache
def public_names() -> dict[int, list[str]]:
    """Address -> the names that other objects use for it, as the compiler writes them."""
    found = defaultdict(list)
    for row in tsv.read(model.OUTPUT):
        if row["name"][:1] in "_?@" and "$" not in row["name"][-9:] and (row["scope"] == "-" or row["name"].startswith("__imp_")):
            found[int(row["rva"], 16)].append(row["name"])
    return dict(found)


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
    function: str = ""                      # SmartHeap: the name of the function that it is
    static: bool = False

    def __contains__(self, rva: int) -> bool:
        return self.start <= rva < self.end


@cache
def ranges() -> dict[str, list[Range]]:
    """Library -> its ranges, object by object in the order in which LINK loaded them."""
    found = defaultdict(list)
    for row in tsv.read(tables.STAND_INS):
        compiler = None if row["compiler"] == "-" else tuple(map(int, row["compiler"].split("/")))
        found[row["library"]].append(Range(row["object"], row["section"], int(row["start"], 16), int(row["end"], 16), compiler))
    return found


class Placeholder(NamedTuple):
    """A function of SmartHeap that LINK dropped."""
    object: str
    name: str
    size: int                               # of the section, rounded up to 16
    relocations: int
    needs: tuple[str, ...]                  # what it referred to, names or addresses, in the order in which the object lists it

    section = ".text"


Piece = Range | Placeholder


def by_function(part: Range) -> list[Piece]:
    """A range of SmartHeap's code -> the functions of its object, in the order that they had there."""
    rows = sorted((row for row in tsv.read(tables.SMARTHEAP) if row["object"] == part.object), key=lambda row: int(row["position"]))
    kept = [int(row["rva"], 16) for row in rows if row["rva"] != "-"]
    if kept != [function.rva for function in tables.functions() if function.rva in part]:
        raise SystemExit(f"[link] {tables.SMARTHEAP}: object {part.object} has other functions than the program")
    ends, found = dict(zip(kept, [*kept[1:], part.end])), []
    for row in rows:
        if row["rva"] == "-":
            needs = () if row["refers_to"] == "-" else tuple(row["refers_to"].split())
            found.append(Placeholder(part.object, row["name"], int(row["length"]), int(row["relocs"]), needs))
        else:
            start = int(row["rva"], 16)
            found.append(part._replace(start=start, end=ends[start], function=row["name"].strip("-") or f"_haw32m_{start:x}",
                                       static=row["state"] == "static"))
    return found


@cache
def pieces(library: str) -> list[Piece]:
    """The sections of a library, object by object, and its common variables."""
    found = [piece for part in ranges()[library]
             for piece in (by_function(part) if library == "haw32m" and part.section == ".text" else [part])]
    kept = {piece.function: piece for piece in found if isinstance(piece, Range)}
    copies = {name: kept[stayed] for name, stayed in FOLDED.items() if stayed in kept}
    return [copies[piece.name]._replace(object=piece.object, function=piece.name)
            if isinstance(piece, Placeholder) and piece.name in copies else piece for piece in found]


def identity(compiler: tuple[int, int] | None) -> list[coff.Symbol]:
    return [coff.Symbol(COMPILER, compiler[0] << 16 | compiler[1], -1, 0, coff.STATIC)] if compiler else []


def cut_out() -> dict[str, list[tuple[int, int]]]:
    """Section -> all ranges of the table that lie in the file."""
    found = defaultdict(list)
    for part in (part for parts in ranges().values() for part in parts):
        if part.section not in (".bss", "common"):
            found[part.section].append((part.start, part.end))
    return found


def references(image: Pe, parts: list[Range]) -> dict[Range, list[tuple[int, int, int]]]:
    """Range of a library, a function or data -> what it refers to: (place, kind of relocation, address)."""
    functions, fields = {function.rva: function for function in tables.functions()}, tables.relocs()
    found = {}
    for part in parts:
        if part.section == ".text":
            sites = [(site, coff.DIR32, image.dword(site) - image.base)      # its switch tables hold addresses, too
                     for site in fields[bisect_left(fields, part.start):bisect_left(fields, part.end)]]
            for start in sorted(functions.keys() & range(part.start, part.end)):
                code = image.read(start, functions[start].code)
                for at in range(len(code) - 4):
                    jump = 1 if code[at] in (0xE8, 0xE9) else 2 if code[at] == 0x0F and code[at + 1] & 0xF0 == 0x80 else 0
                    if jump and at + jump + 4 <= len(code):
                        to = start + at + jump + 4 + struct.unpack_from("<i", code, at + jump)[0]
                        if to in functions and to not in part:
                            sites.append((start + at + jump, coff.REL32, to))
            found[part] = sorted(sites)
        elif part.section not in (".bss", "common"):
            found[part] = [(at, coff.DIR32, to) for at in range(-(-part.start // 4) * 4, part.end - 3, 4)
                           if (to := image.dword(at) - image.base) in functions or any(to in other for other in parts)]
    return found


def stand_in(library: str, imports: dict[str, str]) -> list[bytes]:
    """The objects of a library, made from ranges of the executable."""
    image = Pe(VIEW)
    parts = [piece for piece in pieces(library) if isinstance(piece, Range)]
    refers, slots = references(image, parts), image.imports()
    functions = {part.start: part.function for part in parts if part.function and part.function not in FOLDED}
    named = [(piece.object, int(text, 16)) for piece in pieces(library) if isinstance(piece, Placeholder)
             for text in piece.needs if text.startswith("0x")]
    named += [(part.object, to) for part, sites in refers.items() for _, _, to in sites]
    home = {to: part for _, to in named for part in parts if to in part}
    asked = {to for user, to in named if to in home and home[to].object != user}

    def name(rva: int) -> str:
        """What other objects call an address."""
        if rva in slots:
            return imports.get(slots[rva][1]) or system_imports()[slots[rva][1]]
        if rva in functions:
            return functions[rva]
        if names := public_names().get(rva):
            return names[0]
        if rva in home:
            return f"_{library}_{rva:x}"
        raise SystemExit(f"[link] {tables.STAND_INS}: {library} refers to {rva:#x}, which has no name")

    made = []
    for _, group in groupby(pieces(library), key=lambda part: part.object):
        own = list(group)
        held = [part for part in own if part.section != "common"]
        commons = {name(part.start): coff.Symbol(name(part.start), part.end - part.start, 0, 0, coff.EXTERNAL)
                   for part in reversed(own) if part.section == "common"}           # LINK gives the last one the first place
        sections, anchors, symbols, outside = [], [], dict(commons), {}
        for number, part in enumerate(held, 1):
            anchors.append(coff.Symbol(part.section, 0, number, 0, coff.STATIC, bytes(18)))
            if isinstance(part, Placeholder):
                sections.append(coff.Section(".text", FLAGS[".text"] | coff.COMDAT, b"", part.size))
                symbols[part.name] = coff.Symbol(part.name, 0, number, coff.FUNCTION_TYPE, coff.EXTERNAL)
                continue
            flags = FLAGS[part.section] if part.start % 8 == 0 else FLAGS[part.section] & ~ALIGNMENT | ALIGN_4
            data, kind = b"" if part.section == ".bss" else image.read(part.start, part.end - part.start), 0
            if part.section == ".text":
                kind = coff.FUNCTION_TYPE
            sections.append(coff.Section(part.section, flags | (coff.COMDAT if part.function else 0), data, part.end - part.start))
            shown = {part.function: part.start} if part.function else {
                text: rva for rva in sorted({*public_names(), *asked} & {*range(part.start, part.end)})
                for text in public_names().get(rva) or [name(rva)]}
            storage = coff.STATIC if part.static else coff.EXTERNAL
            symbols |= {text: coff.Symbol(text, rva - part.start, number, kind, storage) for text, rva in shown.items()}

        def symbol(text: str) -> coff.Symbol:
            return symbols.get(text) or outside.setdefault(text, coff.Symbol(text, 0, 0, 0, coff.EXTERNAL))

        def target(to: int) -> tuple[coff.Symbol, int]:
            """The symbol for an address, and how far behind it the address is. What this object alone uses has no symbol."""
            at = next((at for at, mine in enumerate(held) if isinstance(mine, Range) and to in mine), None)
            return (symbol(name(to)), 0) if at is None or name(to) in symbols else (anchors[at], to - held[at].start)

        for section, part, anchor in zip(sections, held, anchors):
            # LINK loads what an object needs in the order of its names. A C compiler lists them function by function, and in each
            # the one first whose first use is last.
            if isinstance(part, Placeholder):
                leads = [target(int(text, 16)) if text.startswith("0x") else (symbol(text), 0) for text in part.needs]
                placeholders.fill(section, part.relocations, leads, anchor)
            else:
                data, sites = bytearray(section.data), refers.get(part, [])
                uses = list(dict.fromkeys(to for _, _, to in sites))
                leads = {to: target(to) for to in (reversed(uses) if part.section == ".text" else uses)}
                for site, kind, to in sites:
                    lead, value = leads[to]
                    struct.pack_into("<I", data, site - part.start, value)
                    section.relocations.append(coff.Relocation(site - part.start, lead, kind))
                section.data = bytes(data)
            if section.once:
                anchor.aux = placeholders.about(section)
        compiler = next(part.compiler for part in own if isinstance(part, Range))
        made.append(coff.Coff(sections, [*identity(compiler), *anchors, *symbols.values(), *outside.values()]))
    return [one.write() for one in made]
