"""homm4.build.vendor - the libraries of other makers that the game was linked with and that we do not have.

    config/retail/vendor-imports.tsv   Bink and Miles: only the DLLs hold code
        --> build/link/binkw32.lib, mss32.lib       import libraries, written here
    config/retail/stand-ins.tsv        SmartHeap, one object of Miles
        --> build/link/haw32m.lib, mss32.lib        cut out of the executable: STAND-INS, NOT RECONSTRUCTED

The libraries of DirectX 8.0 are the SDK's own.

A stand-in is one object with the ranges of the table: code with its relocations, data with its pointers, and the
names that other objects use.

    executable   | ... | 4d98a0  SmartHeap  4df7b0 | runtime ...        .text
                 | ... | 599600            599694 | ...                 .rdata
                                 |
                                 v
    haw32m.obj   .text  .rdata  .data  .bss          _malloc, ??2@YAPAXI@Z, ...

An import library has two objects for its DLL, which LINK loads whenever it takes an import, and one member for each import: an
object in the old form (`lib /link50compat`), only the names in the new one. Bink and Miles have the old form, as the Rich header of
the executable says: 22 objects of LIB 6.00.8447 are 2 + 13 of Bink, 2 + 4 of Miles, and one more import of Miles that was dropped.
"""
from __future__ import annotations

import struct
from bisect import bisect_left
from collections import defaultdict
from functools import cache
from pathlib import Path

from homm4 import model
from homm4.core import coff, tables, tsv, wine
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import SPEC, directx, find_ci, toolchain

IMPORTS = tables.RETAIL / "vendor-imports.tsv"
STAND_INS = tables.RETAIL / "stand-ins.tsv"
FLAGS = {".text": 0x60500020, ".rdata": 0x40400040, ".data": 0xC0400040, ".bss": 0xC0400080}
#: Library -> what dropped functions of a stand-in named, which LINK met and dropped with them. In KERNEL32's import table two names
#: are missing in front of FindClose that only the libraries can have brought: HeapReAlloc is one, since the runtime names it too late.
#: Of the other only the number is known, the name is chosen (docs/cleanup/levers.md).
DROPPED = {"haw32m": ("HeapReAlloc", "HeapSize")}
WORD, SHORT = 0xC0300040, 0xC0200040


def cut_out() -> dict[str, list[tuple[int, int]]]:
    """Section -> the ranges of the executable that are stand-ins in ours: nothing there is recovered, so no figure may count them."""
    found = defaultdict(list)
    for row in tsv.read(STAND_INS):
        if row["section"] not in (".bss", "common"):
            found[row["section"]].append((int(row["start"], 16), int(row["end"], 16)))
    return found


def identity(compiler: tuple[int, int] | None) -> list[coff.Symbol]:
    return [coff.Symbol("@comp.id", compiler[0] << 16 | compiler[1], -1, 0, coff.STATIC)] if compiler else []


def comdat(section: coff.Section, number: int, selection: int, owner: int = 0) -> coff.Symbol:
    """The symbol of a COMDAT section, which says when LINK takes a second copy and which section it follows."""
    aux = struct.pack("<IHHIHB3x", section.size, len(section.relocations), 0, 0, owner, selection)
    return coff.Symbol(section.name, 0, number, 0, coff.STATIC, aux)


def compiler(row: dict[str, str]) -> tuple[int, int] | None:
    return None if row["compiler"] == "-" else tuple(map(int, row["compiler"].split("/")))


def import_library(dll: str, rows: list[dict[str, str]]) -> list[tuple[str, bytes]]:
    """The members of a DLL's import library: descriptor, end of the descriptors, end of the thunks, one for each name."""
    base, lib = dll.rsplit(".", 1)[0], compiler(rows[0])
    head = coff.Symbol(f"__IMPORT_DESCRIPTOR_{base}", 0, 1, 0, coff.EXTERNAL)
    names = [coff.Symbol(".idata$6", 0, 2, 0, coff.STATIC),
             *(coff.Symbol(f".idata${n}", 0xC0000040, 0, 0, coff.SECTION_CLASS) for n in (4, 5))]
    ends = [coff.Symbol(name, 0, 0, 0, coff.EXTERNAL) for name in ("__NULL_IMPORT_DESCRIPTOR", f"\x7f{base}_NULL_THUNK_DATA")]
    text = dll.encode() + b"\0" * (2 - len(dll) % 2)
    descriptor = coff.Section(".idata$2", WORD, bytes(20), 20, [
        coff.Relocation(offset, symbol, coff.DIR32NB) for offset, symbol in zip((12, 0, 16), names)])
    objects = [
        coff.Coff([descriptor, coff.Section(".idata$6", SHORT, text, len(text))],
                  [*identity(lib), head, coff.Symbol(".idata$2", 0xC0000040, 1, 0, coff.SECTION_CLASS), *names, *ends]),
        coff.Coff([coff.Section(".idata$3", WORD, bytes(20), 20)],
                  [*identity(lib), coff.Symbol("__NULL_IMPORT_DESCRIPTOR", 0, 1, 0, coff.EXTERNAL)]),
        coff.Coff([coff.Section(f".idata${n}", WORD, bytes(4), 4) for n in (5, 4)],
                  [*identity(lib), coff.Symbol(ends[1].name, 0, 1, 0, coff.EXTERNAL)])]
    files = [(dll, object_.write()) for object_ in objects]
    for row in sorted(rows, key=lambda row: row["name"]):
        entry = struct.pack("<H", int(row["hint"])) + row["name"].encode() + b"\0"
        entry += b"\0" * (len(entry) % 2)
        word = coff.Section(".idata$6", SHORT | coff.COMDAT, entry, len(entry))
        name, slot = comdat(word, 4, 5, 2), coff.Symbol(f"__imp_{row['symbol']}", 0, 2, 0, coff.EXTERNAL)
        thunk = coff.Section(".text", 0x60200020 | coff.COMDAT, b"\xff\x25\0\0\0\0", 6, [coff.Relocation(2, slot, coff.DIR32)])
        slots = [coff.Section(f".idata${n}", WORD | coff.COMDAT, bytes(4), 4, [coff.Relocation(0, name, coff.DIR32NB)])
                 for n in (5, 4)]
        files.append((dll, coff.Coff([thunk, *slots, word], [
            *identity(lib), comdat(thunk, 1, 1), coff.Symbol(row["symbol"], 0, 1, coff.FUNCTION_TYPE, coff.EXTERNAL),
            comdat(slots[0], 2, 1), slot, comdat(slots[1], 3, 5, 2), name,
            coff.Symbol(head.name, 0, 0, 0, coff.EXTERNAL)]).write()))
    return files


@cache
def public_names() -> dict[int, list[str]]:
    """Address -> the names that other objects use for it, as the compiler writes them."""
    found = defaultdict(list)
    for row in tsv.read(model.OUTPUT):
        if row["name"][:1] in "_?@" and "$" not in row["name"][-9:] and (row["scope"] == "-" or row["name"].startswith("__imp_")):
            found[int(row["rva"], 16)].append(row["name"])
    return found


@cache
def system_imports() -> dict[str, str]:
    """EnterCriticalSection -> __imp__EnterCriticalSection@4, from the import libraries of Windows."""
    folder, found = toolchain(SPEC["toolchain"]["default"]) / "lib", {}
    for library in ("KERNEL32.LIB", "USER32.LIB"):
        for name in coff.public_names(find_ci(folder, library)):
            if name.startswith("__imp__"):
                found[name[7:].partition("@")[0]] = name
    return found


def stand_in(rows: list[dict[str, str]], imports: dict[str, str]) -> bytes:
    """One object from ranges of the executable."""
    image, fields = Pe(VIEW), tables.relocs()
    ranges = [(row["section"], int(row["start"], 16), int(row["end"], 16)) for row in rows if row["section"] != "common"]
    commons = {int(row["start"], 16): coff.Symbol(f"_{row['library']}_{row['start'][2:]}",
                                                  int(row["end"], 16) - int(row["start"], 16),
                                                  0, 0, coff.EXTERNAL) for row in rows if row["section"] == "common"}
    functions = {function.rva: function for function in tables.functions()}
    slots, outside, symbols = image.imports(), {}, []
    sections = [coff.Section(name, FLAGS[name], b"" if name == ".bss" else image.read(start, end - start), end - start)
                for name, start, end in ranges]
    anchors = [coff.Symbol(name, 0, number, 0, coff.STATIC, bytes(18)) for number, (name, _, _) in enumerate(ranges, 1)]

    def target(rva: int) -> tuple[coff.Symbol, int] | None:
        """The symbol of an address and what to add to it."""
        for anchor, (_, start, end) in zip(anchors, ranges):
            if start <= rva < end:
                return anchor, rva - start
        for start, common in commons.items():
            if start <= rva < start + common.value:
                return common, rva - start
        if rva in slots:
            _, name = slots[rva]
            name = imports.get(name) or system_imports()[name]
        elif rva in functions and public_names()[rva]:
            name = public_names()[rva][0]
        else:
            return None
        return outside.setdefault(rva, coff.Symbol(name, 0, 0, 0, coff.EXTERNAL)), 0

    for section, (name, start, end) in zip(sections, ranges):
        data, found = bytearray(section.data), []
        if name == ".text":
            found = [(site, coff.DIR32) for site in fields[bisect_left(fields, start):bisect_left(fields, end)]]
            for rva in functions.keys() & range(start, end):
                code = image.read(rva, functions[rva].code)
                for at in range(len(code) - 4):
                    jump = 1 if code[at] in (0xE8, 0xE9) else 2 if code[at] == 0x0F and code[at + 1] & 0xF0 == 0x80 else 0
                    if jump and at + jump + 4 <= len(code):
                        to = rva + at + jump + 4 + struct.unpack_from("<i", code, at + jump)[0]
                        if to in functions and not start <= to < end:
                            found.append((rva + at + jump, coff.REL32))
        elif name != ".bss":
            found = [(at, coff.DIR32) for at in range(-(-start // 4) * 4, end - 3, 4)
                     if (to := image.dword(at) - image.base) in functions
                     or any(low <= to < high for _, low, high in ranges)]
        for site, kind in sorted(found):
            to = image.dword(site) - image.base if kind == coff.DIR32 else \
                site + 4 + struct.unpack("<i", image.read(site, 4))[0]
            if (place := target(to)) is None:
                raise SystemExit(f"[link] {STAND_INS}: {site:#x} refers to {to:#x}, which has no name")
            struct.pack_into("<I", data, site - start, place[1])
            section.relocations.append(coff.Relocation(site - start, place[0], kind))
        section.data = bytes(data)
    for number, (name, start, end) in enumerate(ranges, 1):
        for rva in sorted(public_names().keys() & range(start, end)):
            kind = coff.FUNCTION_TYPE if name == ".text" else 0
            symbols += [coff.Symbol(text, rva - start, number, kind, coff.EXTERNAL) for text in public_names()[rva]]
    # LINK loads what the object needs in the order of these symbols: that of the hints and of the runtime in the original.
    needed = [outside[rva] for rva in sorted(outside, key=lambda rva: image.dword(rva) if rva in slots else rva)]
    dropped = [coff.Symbol(system_imports()[name], 0, 0, 0, coff.EXTERNAL) for name in DROPPED.get(rows[0]["library"], ())]
    return coff.Coff(sections, [*identity(compiler(rows[0])), *anchors, *symbols, *commons.values(), *needed, *dropped]).write()


def libraries(folder: Path) -> dict[str, int]:
    """Write every library of the two tables into `folder`; name -> how many of its bytes are the original's own."""
    files, own = defaultdict(list), defaultdict(int)
    imports, stand_ins = defaultdict(list), defaultdict(list)
    for row in tsv.read(IMPORTS):
        imports[row["dll"]].append(row)
    for row in tsv.read(STAND_INS):
        stand_ins[row["library"]].append(row)
        own[row["library"]] += (int(row["end"], 16) - int(row["start"], 16)) * (row["section"] not in (".bss", "common"))
    symbols = {row["name"]: f"__imp_{row['symbol']}" for rows in imports.values() for row in rows}
    for dll, rows in imports.items():
        files[dll.rsplit(".", 1)[0].lower()] += import_library(dll, rows)
    for library, rows in stand_ins.items():
        files[library].append((f"{library}.obj", stand_in(rows, symbols)))
    for library, objects in files.items():
        coff.archive(folder / f"{library}.lib", objects)
    return {library: own[library] for library in files}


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
