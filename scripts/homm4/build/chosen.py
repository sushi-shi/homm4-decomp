"""Which of several equal functions the stock LINK keeps, without a link.

LINK 6.00.8447 lists every function that has a section of its own, in the order in which it read them: the objects of its
command line, then the members of the libraries as its search took them. It sorts that list by length and number of relocations
with the `qsort` of MSVCRT.DLL, which does not keep the order of equal entries, and of several functions that are equal the first
of the sorted list stays. Functions that it drops later stand in the list as well, so one function more or fewer anywhere
changes the choice everywhere. This module makes that list and that sort from the files of a link's folder:

    places = chosen.places(folder)          # (module, section from 1) -> its place in the sorted list

A module is the stem of an object of the command line (`abbreviate_number`), or `libcmt/throw` for a member of a library. The
model is held against a real link by `homm4 link --exact`: where it names another copy than LINK took, the image has a function at
another address, and the command says so.

How LINK goes through the libraries: it keeps the names that nobody has defined yet in the order in which it met them, those that
an object asks for with `/include` first among that object's. It walks through the libraries in their order, and in each one
through the open names from the first to the last; a member that it takes puts what it needs at the end of that list. It starts
again with the first library until a round takes nothing.
"""

from __future__ import annotations

import re
import struct
from pathlib import Path
from typing import NamedTuple

from homm4.build import vendor
from homm4.core import coff, image
from homm4.core.exact_link import ASSOCIATIVE, INITIALIZER

DEFAULTLIB = re.compile(rb'[/-]defaultlib:("[^"]+"|[^\s\0]+)', re.I)
ENTRY = "_WinMainCRTStartup"                    # LINK looks for the entry point last
IMPORT = b"\0\0\xff\xff"                        # the short form of an import: it defines the name and `__imp_` of it
INCLUDE = re.compile(rb"[/-]include:(\S+)", re.I)
EXECUTE = 0x20000000
SMALL = 8                                       # up to so many entries MSVCRT's qsort sorts by selection


class Listed(NamedTuple):
    """A function in a section of its own, as LINK lists it."""
    module: str
    section: int                                # from 1
    size: int
    relocations: int


def defaults(data: bytes) -> list[str]:
    """The libraries that this object requests, in directive order. A name can omit the extension."""
    if data[:2] != b"\x4c\x01" or b".drectve" not in data:
        return []
    names = []
    for section in coff.Coff.parse(data, "default libraries").sections:
        if section.name == ".drectve":
            for value in DEFAULTLIB.findall(section.data):
                name = value.strip(b'"').decode("latin-1").lower()
                names.append(name if name.endswith(".lib") else name + ".lib")
    return names


def wanted(data: bytes) -> tuple[list[str], list[str]]:
    """The names that an object or the member of a library needs, in LINK's order, and those that it defines."""
    if data[:4] == IMPORT:
        name, library = (part.decode("latin-1") for part in data[20:].split(b"\0")[:2])
        return ["__IMPORT_DESCRIPTOR_" + library.rsplit(".", 1)[0]], [name, "__imp_" + name]
    # OLDNAMES members have no machine and one empty section. Their weak
    # symbols request the actual runtime functions in a later library pass.
    if data[:2] != b"\x4c\x01" and data[:4] != b"\0\0\1\0":
        return [], []
    object_ = coff.Coff.parse(data, "a member", neutral=True)
    needs = [match.decode("latin-1") for match in INCLUDE.findall(data)] if b"include:" in data.lower() else []
    defines = []
    for symbol in object_.symbols:
        if symbol.storage == coff.EXTERNAL and symbol.section == 0 and symbol.value == 0:
            needs.append(symbol.name)
        elif symbol.storage == coff.EXTERNAL or symbol.storage == coff.WEAK and data[:2] == b"\0\0":
            defines.append(symbol.name)
        elif symbol.storage == coff.WEAK:
            needs.append(symbol.name)
    return needs, defines


class Library:
    """An archive: which member supplies a name, by its first directory."""

    def __init__(self, path: Path):
        self.name, self.data = path.stem.lower(), path.read_bytes()
        body = self.data[68:68 + int(self.data[56:66])]
        count = struct.unpack_from(">I", body)[0]
        offsets, names = struct.unpack_from(f">{count}I", body, 4), body[4 + 4 * count:].split(b"\0")[:count]
        self.supplies = {name.decode("latin-1"): offset for name, offset in reversed(list(zip(names, offsets)))}
        self.long, at = b"", 8
        while at + 60 <= len(self.data):
            name, size = self.data[at:at + 16].strip(), int(self.data[at + 48:at + 58])
            if name == b"//":
                self.long = self.data[at + 60:at + 60 + size]
            if name not in (b"/", b"//"):
                break
            at += 60 + size + size % 2

    def member(self, offset: int) -> tuple[str, bytes]:
        name, size = self.data[offset:offset + 16].decode("latin-1").strip(), int(self.data[offset + 48:offset + 58])
        if name[:1] == "/" and name[1:].isdigit():
            name = re.split(rb"[\0\n]", self.long[int(name[1:]):], maxsplit=1)[0].decode("latin-1")
        return name.rstrip("/").replace("\\", "/").rsplit("/", 1)[-1].removesuffix(".obj"), self.data[offset + 60:offset + 60 + size]


def command_line(folder: Path) -> tuple[list[tuple[str, bytes]], list[Path]]:
    """The objects that LINK is given, and the libraries in the order in which it searches them."""
    response = image.filename(".rsp")
    objects, libraries = [], []
    for line in (folder / response).read_text().split():
        path = Path(line.strip('"').replace("\\", "/"))
        if path.suffix.lower() == ".obj":
            objects.append((path.stem, (folder / path).read_bytes()))
        elif path.suffix.lower() == ".lib":
            libraries.append(path.name)
    files = {path.name.lower(): path for place in reversed([folder, *vendor.places()]) for path in place.iterdir()}
    # A short import has no code sections to sort. Some of the SDK's
    # import libraries also contain ordinary objects that do contribute.
    names = [name.lower() for name in libraries]
    names.extend(name for _, data in objects for name in defaults(data))
    return objects, [files[name] for name in dict.fromkeys(names)]


def taken(objects: list[tuple[str, bytes]], libraries: list[Path]) -> list[tuple[str, bytes]]:
    """The members of the libraries that LINK takes, in its order."""
    have, known, open_, members, used = set(), set(), [], [], set()

    def read(data: bytes) -> None:
        needs, defines = wanted(data)
        have.update(defines)
        for name in needs:
            if name not in known:
                known.add(name)
                open_.append(name)

    for _, data in objects:
        read(data)
    known.add(ENTRY)
    open_.append(ENTRY)
    shelves = [Library(path) for path in libraries]
    folders = list(dict.fromkeys(path.parent for path in libraries))
    files = {path.name.lower(): path for folder in reversed(folders) for path in folder.iterdir()}
    found = {path.name.lower() for path in libraries}
    while True:
        before = len(members)
        for library in shelves:
            at = 0
            while at < len(open_):
                name, at = open_[at], at + 1
                offset = library.supplies.get(name)
                if name in have or offset is None or (library.name, offset) in used:
                    continue
                used.add((library.name, offset))
                member, data = library.member(offset)
                members.append((f"{library.name}/{member}", data))
                read(data)
                # For example, only a member of MFC asks for CTL3D32S.
                for requested in defaults(data):
                    if requested not in found:
                        shelves.append(Library(files[requested]))
                        found.add(requested)
        if len(members) == before:
            return members


def listed(module: str, data: bytes, seen: set[str]) -> list[Listed]:
    """The functions of an object that LINK lists: each section of code that is taken once, unless an earlier object had its name."""
    object_ = coff.Coff.parse(data, module)
    record, name = {}, {}
    for symbol in object_.symbols:
        if symbol.section <= 0:
            continue
        if (symbol.storage == coff.STATIC and symbol.aux and symbol.name == object_.sections[symbol.section - 1].name
                and symbol.section not in record):
            record[symbol.section] = symbol.aux[14], struct.unpack_from("<H", symbol.aux, 12)[0]
        elif symbol.section in record and symbol.section not in name and symbol.storage in (coff.EXTERNAL, coff.STATIC):
            name[symbol.section] = symbol
    found, dropped = [], set()
    for number, section in enumerate(object_.sections, 1):
        if not section.once or number not in record:
            continue
        kind, parent = record[number]
        symbol = None if kind == ASSOCIATIVE else name.get(number)
        if kind == ASSOCIATIVE:
            if parent in dropped:
                dropped.add(number)
                continue
        elif symbol is None or symbol.storage != coff.STATIC:
            public = symbol.name if symbol is not None else ""
            if public in seen:
                dropped.add(number)
                continue
            seen.add(public)
        if section.flags & EXECUTE and section.size and not (symbol is not None and symbol.name.startswith(INITIALIZER)):
            found.append(Listed(module, number, section.size, len(section.relocations)))
    return found


def sorted_as_link(entries: list[Listed]) -> list[Listed]:
    """The list after the `qsort` of MSVCRT.DLL 6.0 with LINK's comparison: by length, then by number of relocations."""
    order, key = list(entries), [(entry.size, entry.relocations) for entry in entries]

    def swap(a: int, b: int) -> None:
        order[a], order[b], key[a], key[b] = order[b], order[a], key[b], key[a]

    parts = [(0, len(order) - 1)]
    while parts:
        low, high = parts.pop()
        if high - low + 1 <= SMALL:
            while high > low:
                top = low
                for at in range(low + 1, high + 1):
                    if key[at] > key[top]:
                        top = at
                swap(top, high)
                high -= 1
            continue
        swap(low + (high - low + 1) // 2, low)
        up, down, pivot = low, high + 1, key[low]
        while True:
            up += 1
            while up <= high and key[up] <= pivot:
                up += 1
            down -= 1
            while down > low and key[down] >= pivot:
                down -= 1
            if down < up:
                break
            swap(up, down)
        swap(low, down)
        if low + 1 < down:
            parts.append((low, down - 1))
        if up < high:
            parts.append((up, high))
    return order


def places(folder: Path) -> dict[tuple[str, int], int]:
    """(module, section) -> the place of that function in LINK's sorted list, for the files that the link of this folder reads."""
    objects, libraries = command_line(folder)
    seen: set[str] = set()
    entries = [entry for module, data in (*objects, *taken(objects, libraries)) if data[:2] == b"\x4c\x01"
               for entry in listed(module, data, seen)]
    return {(entry.module, entry.section): place for place, entry in enumerate(sorted_as_link(entries))}
