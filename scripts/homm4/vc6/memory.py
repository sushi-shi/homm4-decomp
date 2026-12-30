"""homm4.vc6.memory - what the compiler's first pass takes of its memory for a unit, and where that puts the records of its classes.

    tools/vc6/memory.c + places.tsv --> build/vc6/<compiler>/memory/        CL with the shim as C1XX.DLL
    a unit --that CL--> build/vc6/memory/<unit>/   requests.bin  .txt       what the pass takes, and for which line and class
    tools/vc6/heap.c --cc--> build/vc6/heap.so                              the same memory, calculated

The pass writes type information and adjustors in the order of the classes in its memory (`key`; docs/matching/README.md, "What the
order of code and data says"). What is taken in front of a class moves it. So when the requests of a unit are known, one can calculate the
order of its classes with some declarations more, in a millisecond and without compiling.

The object of the watched compiler is compared with that of the untouched one and thrown away.
"""
from __future__ import annotations

import ctypes
import hashlib
import re
import shutil
import subprocess
from array import array
from bisect import bisect_right
from collections.abc import Iterable, Sequence
from dataclasses import dataclass
from functools import cache, cached_property
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.compile import cc
from homm4.core.project import sources
from homm4.vc6 import places, shim

DLL, OUT, LIBRARY = "C1XX.DLL", places.OUT / "memory", places.OUT / "heap.so"
#: An instruction that changes the pointer of a pool or of the heap, or that is about to: it takes the address of a heap by number.
CHANGES = re.compile(r"mov dword ptr \[R\], |add e\w\w, R|lea e\w\w, \[e|mov e\w\w, dword ptr \[e")
POOLS, POOL_SIZE = 10, 16
HEAP = 10                               # as in memory.c: a request of the heap itself
FORWARD = ((4, 16), (HEAP, 0), (HEAP, 48), (9, 20), (HEAP, 72))         # what the first mention of a class takes; 0: for its name
MOST = 8                                # as CHANGES in heap.c


def request(source: int, size: int) -> int:
    return size << 4 | source


def key(address: int) -> int:
    """What decides the order of two classes, as in heap.c."""
    return address >> 2 & 0xFFF


# ---------------------------------------------------------------- the watched compiler
def sites(compiler: str) -> str:
    """sites.h: a hook at each instruction that changes a pointer of the memory."""
    code, pools = places.code(compiler, DLL), places.place(compiler, DLL, "pools").rva
    pointers = {places.place(compiler, DLL, "heaps").rva, *(pools + POOL_SIZE * number for number in range(POOLS))}
    return "".join(f"    {{{shim.hook('a pointer', code.at[item], places.pattern(code, item))}, onChange}},\n"
                   for item, refers in enumerate(code.refers) if refers in pointers and CHANGES.match(code.text[item]))


@cache
def overlay(compiler: str, more: int = 0) -> tuple[Path, str]:
    """CL.EXE of the copied toolchain, and the key of what it was made from."""
    folder = shim.folder_of(compiler, more, "memory")
    texts = shim.texts(compiler, "memory.c", DLL, sites=sites(compiler))
    shim.make(folder, compiler, DLL, texts, more)
    return folder / "CL.EXE", shim.key(texts)


def capture(unit: str) -> Path:
    """The folder with the requests of a unit, brought up to date with its object."""
    folder, (cl, made_from) = OUT / unit, overlay(sources()[unit].compiler, cc.names_more(unit))
    record, now = folder / "key", cc.wanted(unit) + made_from
    untouched = shim.direct(unit)
    if record.is_file() and record.read_text() == now:
        return folder
    shutil.rmtree(folder, ignore_errors=True)           # /Yc begins with the header's file if that is there already
    folder.mkdir(parents=True)
    out = folder / "watched.obj"
    cc.compile_to(out, unit, cc.flags_of(unit), cl, VC6_MEMORY="requests")
    if out.read_bytes() != untouched:
        raise SystemExit(f"[vc6] {unit}: the watched compiler makes another object")
    for path in (out, *folder.glob("*.pch")):
        path.unlink()
    record.write_text(now)
    return folder


# ---------------------------------------------------------------- the requests of a unit
class Class(NamedTuple):
    request: int                        # its record
    address: int                        # there, from the start of the heap
    name: str                           # without its scope; an instance of a template begins with `?$` and has its arguments


@dataclass(frozen=True)
class Requests:
    """What the first pass takes for a unit, behind its precompiled header."""
    words: array                        # bytes * 16 + from where
    classes: tuple[Class, ...]
    lines: tuple[tuple[int, int], ...] = ()         # (request, line of the unit's own source from there on, 0 in another file)

    @classmethod
    def read(cls, folder: Path) -> Requests:
        words, lines, classes, end = array("I", (folder / "requests.bin").read_bytes()), [], [], None
        for text in (folder / "requests.txt").read_text("latin-1").splitlines():
            kind, *fields = text.split("\t")
            if kind == "line":
                lines.append((int(fields[0]), int(fields[1])))
            elif kind == "class":
                classes.append(Class(int(fields[0]), int(fields[1]), model.plain(fields[2])))
            else:
                end = int(fields[0])
        if end != len(words):
            raise SystemExit(f"[vc6] {folder}: {len(words)} requests, and the pass wrote {end}")
        return cls(words, tuple(classes), tuple(lines))

    @cached_property
    def first(self) -> dict[int, int]:
        """Line of the unit's own source -> the first request that is made for it."""
        found: dict[int, int] = {}
        for at, line in self.lines:
            if line:
                found.setdefault(line, at)
        return found

    def more(self, inserts: Iterable[tuple[int, Sequence[int]]]) -> Requests:
        """With other requests in front of some of these."""
        words, last, ends, added = array("I"), 0, [], [0]
        for at, wanted in sorted(inserts, key=lambda insert: insert[0]):
            words += self.words[last:at]
            words.extend(wanted)
            last = at
            ends.append(at)
            added.append(added[-1] + len(wanted))
        words += self.words[last:]
        return Requests(words, tuple(one._replace(request=one.request + added[bisect_right(ends, one.request)]) for one in self.classes))

    def is_forward(self, number: int) -> bool:
        """Whether the class is made by its name alone, so that a declaration in front takes the place of all of it."""
        at = self.classes[number].request - 2
        return at >= 0 and tuple(word & 15 for word in self.words[at:at + 5]) == tuple(source for source, _ in FORWARD) \
            and self.words[at + 2:at + 5].tolist() == [request(*one) for one in FORWARD[2:]]

    def earlier(self, moves: Iterable[tuple[int, int]]) -> Requests:
        """With classes named earlier: (number of the class, the request in front of which it is named now)."""
        moves = sorted(moves, key=lambda move: move[1])
        inserts, gone = [], set()
        for number, at in moves:
            start = self.classes[number].request - 2
            inserts.append((at, self.words[start:start + 5].tolist()))
            gone.update(range(start, start + 5))
        # What goes away stays as a request for nothing, so that the others keep their numbers.
        words = self.words[:]
        for at in gone:
            words[at] = request(HEAP, 0)
        found = Requests(words, self.classes).more(inserts)
        classes = list(found.classes)
        for before, (number, at) in enumerate(moves):
            classes[number] = classes[number]._replace(request=at + 5 * before + 2)
        return Requests(found.words, tuple(classes))


# ---------------------------------------------------------------- the calculation
class Condition(NamedTuple):
    """The class `low` has a lower key than `high`. Each is a number of a class, or -1 - KEY for one of the precompiled header."""
    low: int
    high: int


@dataclass(frozen=True)
class Order:
    """What the classes of a unit have to fulfil together."""
    conditions: tuple[Condition, ...] = ()
    #: If one of these two is not empty: of all these classes the lowest is one that the unit does not write.
    written: tuple[int, ...] = ()
    unwritten: tuple[int, ...] = ()


class Change(NamedTuple):
    """Declarations in front of a request."""
    at: int
    times: int
    kind: int


class _Condition(ctypes.Structure):
    _fields_ = [("later", ctypes.c_int), ("other", ctypes.c_int), ("above", ctypes.c_int)]


class _Unit(ctypes.Structure):
    _fields_ = [(name, ctypes.c_int) for name in ("requests", "classes", "conditions", "places", "kinds")] + [
        ("request", ctypes.c_void_p), ("record", ctypes.POINTER(ctypes.c_int)), ("condition", ctypes.POINTER(_Condition)),
        ("role", ctypes.c_char_p), ("lowest_written", ctypes.c_int), ("place", ctypes.POINTER(ctypes.c_int)),
        ("kind", ctypes.POINTER(ctypes.c_int)), ("asked", ctypes.POINTER(ctypes.c_uint))]


class _Change(ctypes.Structure):
    _fields_ = [("place", ctypes.c_int), ("times", ctypes.c_int), ("kind", ctypes.c_int)]


class _Answer(ctypes.Structure):
    _fields_ = [("count", ctypes.c_int), ("change", _Change * MOST)]


@cache
def library() -> ctypes.CDLL:
    """heap.c, compiled for this machine."""
    source = shim.SOURCES / "heap.c"
    command = ["cc", "-O2", "-std=gnu11", "-Wall", "-Werror", "-Wno-parentheses", "-shared", "-fPIC"]
    record, now = LIBRARY.with_suffix(".key"), hashlib.sha256(source.read_bytes()).hexdigest() + " ".join(command)
    if not (record.is_file() and record.read_text() == now):
        LIBRARY.parent.mkdir(parents=True, exist_ok=True)
        try:
            subprocess.run([*command, "-o", str(LIBRARY), str(source)], check=True)
        except FileNotFoundError:
            raise SystemExit("[vc6] no C compiler `cc` on PATH: run inside `nix develop`") from None
        record.write_text(now)
    found = ctypes.CDLL(str(LIBRARY))
    found.replay.argtypes = [ctypes.POINTER(_Unit), ctypes.POINTER(ctypes.c_int)]
    found.search.argtypes = [ctypes.POINTER(_Unit), ctypes.c_double, ctypes.c_int, ctypes.POINTER(_Answer)]
    return found


class Heap:
    """The memory of the first pass for some requests, with what the classes have to fulfil."""

    def __init__(self, requests: Requests, order: Order = Order(), at: Sequence[int] = (), kinds: Sequence[Sequence[int]] = ()):
        self.requests, self.at, count = requests, at, len(requests.classes)
        self.by_request = sorted(range(count), key=lambda number: requests.classes[number].request)
        rank = {number: at for at, number in enumerate(self.by_request)}
        fixed = [-1 - number for number in order.written if number < 0]
        roles = bytearray(count)
        for role, numbers in enumerate((order.written, order.unwritten), 1):
            for number in numbers:
                if number >= 0:
                    roles[rank[number]] = role
        self.roles, rows = bytes(roles), []
        for low, high in order.conditions:
            low, high = (rank[number] if number >= 0 else number for number in (low, high))
            rows.append((high, low, 1) if low < high else (low, high, 0))
        ends = [0]
        for kind in kinds:
            ends.append(ends[-1] + len(kind))
        words = [word for kind in kinds for word in kind]
        self.unit = _Unit(
            len(requests.words), count, len(rows), len(at), len(kinds), requests.words.buffer_info()[0],
            (ctypes.c_int * count)(*(requests.classes[number].request for number in self.by_request)),
            (_Condition * len(rows))(*(_Condition(*row) for row in sorted(rows))),
            self.roles if order.written or order.unwritten else None, min(fixed, default=1 << 20),
            (ctypes.c_int * len(at))(*at), (ctypes.c_int * len(ends))(*ends), (ctypes.c_uint * len(words))(*words))

    def keys(self) -> tuple[bool, list[int]]:
        """Whether the classes fulfil everything, and the key of each."""
        found = (ctypes.c_int * len(self.requests.classes))()
        holds = library().replay(ctypes.byref(self.unit), found) == len(self.requests.words)
        keys = [0] * len(found)
        for number, one in zip(self.by_request, found):
            keys[number] = one
        return holds, keys

    def search(self, seconds: float, most: int) -> list[tuple[Change, ...]]:
        """Up to `most` answers that fulfil everything, each some declarations in front of the requests `at`. First one change alone, and only
        when that gives nothing more than one."""
        answers = (_Answer * most)()
        count = library().search(ctypes.byref(self.unit), seconds, most, answers)
        return [tuple(Change(self.at[change.place], change.times, change.kind) for change in answer.change[:answer.count])
                for answer in answers[:count]]


def read(unit: str) -> Requests:
    return Requests.read(OUT / unit)
