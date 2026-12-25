"""homm4.vc6.il - what the first pass of the compiler hands to the second: functions as lists of tuples.

    ilex   the tuples of all functions, each an opcode and its operands
    ilgl   a record for each symbol; that of a function holds the place of its tuples and its cost

A unit with a precompiled header has only its own functions there. Those of the header stand in the .pch, which the
second pass reads too, and ilgl has a record for each of them that the unit uses.

The cost, with which the second pass decides about inlining, is the number of a function's tuples. Tuples with the
opcode 4F (lines, files, warnings) say something about the source and are not counted. The operands of each opcode
stand in tables of the first pass and are read from there, so `check` is a test of everything in this file: one
wrong operand and the counts no longer agree with the costs of the records.
"""
from __future__ import annotations

import argparse
import re
import struct
from collections import defaultdict
from collections.abc import Callable
from dataclasses import dataclass, field
from functools import cache
from itertools import groupby
from pathlib import Path

from homm4.compile import cc
from homm4.core import tsv, wine
from homm4.core.project import sources
from homm4.sema import function, inlines
from homm4.vc6 import places, shim

INFO, OPEN, FUNCTION, END_OF_UNIT = 0x4F, 0x53, 0x26, 0x4D      # opcodes
LINE, FILE, WARNINGS, BODY = 0x01, 0x02, 0x23, 0x1F             # what an info tuple is about


class Desync(ValueError):
    """The bytes are not what the tables say."""


@dataclass(frozen=True)
class Formats:
    tuples: list[bytes]         # by opcode: a code for each operand
    infos: list[bytes]
    save_limit: int             # an ordinary function of this cost or more is not kept for inlining


@cache
def formats(compiler: str, dll: str) -> Formats:
    pe = places.dll(compiler, dll)

    def table(name: str, count: int) -> list[bytes]:
        start = places.place(compiler, dll, name).rva
        pointers = [pe.dword(start + 8 * i) for i in range(count)]
        return [pe.cstring(pointer - pe.base) if pointer else b"" for pointer in pointers]

    return Formats(table("tupleFormats", places.place(compiler, dll, "tupleOpcodes").value),
                   table("infoFormats", 0x29), places.place(compiler, dll, "inlineSaveLimit").value)


class Reader:
    def __init__(self, data: bytes, at: int, compiler: str):
        self.data, self.at = data, at
        self.code: Callable[[], tuple[int, int]] = {"msvc6-sp3": self._code_sp3, "msvc6-sp5": self._code_sp5}[compiler]

    def byte(self) -> int:
        if self.at >= len(self.data):
            raise Desync(f"an operand runs past the end at {self.at:#x}")
        self.at += 1
        return self.data[self.at - 1]

    def word(self) -> int:
        return self.byte() | self.byte() << 8

    def dword(self) -> int:
        return self.word() | self.word() << 16

    def number(self) -> int:
        """One byte, or 80 and a dword."""
        value = self.byte()
        return _signed(self.dword(), 32) if value == 0x80 else _signed(value, 8)

    def short(self) -> int:
        """One byte, or 80 and a word."""
        value = self.byte()
        return _signed(self.word(), 16) if value == 0x80 else _signed(value, 8)

    def handle(self) -> int:
        """The number of a symbol: 15 bits, or 31 with bit 15 set."""
        value = self.word()
        return (value & 0x7FFF) | self.word() << 15 if value & 0x8000 else value

    # A type is a code: the kind in bits 0-3 and the size from bit 4 on. A code above 7F takes more bytes, the
    # highest first, each with 80 added.
    def _code_sp3(self) -> tuple[int, int]:
        """The size takes bits 4-11, flags lie above."""
        first = self.byte()
        code = (first & 0x7F) << 8 | self.byte() if first & 0x80 else first
        return code, code >> 4 & 0xFF

    def _code_sp5(self) -> tuple[int, int]:
        """The size takes bits 4-8, log2 of the alignment + 1 bits 9-11, flags lie above; bit 14 announces a third
        byte, which holds bits 16-22 and stands in the middle. Only a declared alignment needs it."""
        first = self.byte()
        if not first & 0x80:
            return first, first >> 4
        code = (first & 0x7F) << 8
        if code & 0x4000:
            code |= (self.byte() & 0x7F) << 16
        code |= self.byte()
        return code, code >> 4 & 0x1F

    def type(self) -> tuple[int, int, int]:
        """The type of an operand: code, kind, size. A structure (kind 6) without a size has it behind the code."""
        code, size = self.code()
        kind = code & 0xF
        return code, kind, self.number() if kind == 6 and size == 0 else size

    def constant(self, kind: int, size: int) -> object:
        if kind in (1, 2):                              # whole numbers
            first = self.byte()
            if first != 0x80:
                return _signed(first, 8)
            return sum(self.dword() << 32 * i for i in range(max(1, size // 4)))
        if kind in (5, 10):                             # floating: 80 bits and a word
            return bytes(self.byte() for _ in range(12)).hex()
        if kind in (3, 6, 7):                           # addresses
            return self.number()
        if kind == 0:
            return None
        raise Desync(f"a constant of the unknown kind {kind} at {self.at:#x}")


def _signed(value: int, bits: int) -> int:
    return value - (1 << bits) if value >> bits - 1 else value


@dataclass
class Tuple:
    at: int
    opcode: int
    operands: list


#: Codes of the tables that write nothing.
SILENT = frozenset((0x04, 0x05, 0x09, 0x0C, 0x0F, 0x10, 0x12, 0x13, 0x19, 0x1B, 0x70))


def read_tuple(reader: Reader, known: Formats) -> Tuple:
    found = Tuple(reader.at, reader.byte(), [])
    if found.opcode == INFO:
        found.operands = _info(reader, known, found.at)
        return found
    if found.opcode >= len(known.tuples):
        raise Desync(f"no opcode {found.opcode:#x} at {found.at:#x}")
    for code in known.tuples[found.opcode]:
        if code in (0x01, 0x03, 0x07, 0x0D, 0x0E):
            found.operands.append(reader.byte())
        elif code in (0x02, 0x14, 0x16):
            found.operands.append(reader.number())
        elif code == 0x06:
            found.operands.append(("type", *reader.type()))
        elif code in (0x08, 0x11):
            found.operands.append(("symbol", reader.handle()))
        elif code == 0x0B:
            type_ = reader.type()
            found.operands += [("type", *type_), reader.constant(*type_[1:])]
        elif code == 0x15:
            found.operands.append((reader.handle(), reader.handle(), reader.short()))
        elif code not in SILENT:
            raise Desync(f"opcode {found.opcode:#x} has an operand of the unknown code {code:#x}")
    return found


def _info(reader: Reader, known: Formats, at: int) -> list:
    about = reader.byte()
    values = [about]
    if about == WARNINGS:                               # pairs of a warning and its state, up to -1
        while (number := reader.short()) != -1:
            values.append((number, reader.byte()))
        return values
    if about >= len(known.infos):
        raise Desync(f"no info tuple {about:#x} at {at:#x}")
    for code in known.infos[about]:
        if code == 0x14:
            values.append(reader.number())
        elif code in (0x01, 0x02, 0x0E, 0x15):
            values.append(reader.short())
        elif code == 0x03:
            values.append(reader.handle())
        elif code == 0x0D:
            values.append(reader.byte())
        elif code == 0x0C:                              # a counted block: inline assembler
            values.append(bytes(reader.byte() for _ in range(reader.short())))
        else:
            raise Desync(f"info tuple {about:#x} has an operand of the unknown code {code:#x}")
    return values


# ---------------------------------------------------------------- functions
@dataclass
class Body:
    start: int
    tuples: list[Tuple] = field(default_factory=list)
    name: str | None = None             # None and no cost: nothing uses the function, and ilgl does not mention it
    stored: int | None = None           # the cost in the record
    flags: int = 0                      # 40: the body is kept for inlining

    @property
    def counted(self) -> list[Tuple]:
        return [one for one in self.tuples if one.opcode != INFO]

    @property
    def cost(self) -> int:
        """As the record holds it: at most 65535, and read as a signed word."""
        return _signed(min(len(self.counted), 0xFFFF), 16)


@dataclass
class Unit:
    bodies: list[Body]
    names: dict[int, str]               # of the symbols and source files, by handle
    formats: Formats

    def lines(self, body: Body) -> list[tuple[str, int, Tuple]]:
        """The counted tuples with the source file and line that they came from."""
        file, line, found = "?", 0, []
        for one in body.tuples:
            if one.opcode != INFO:
                found.append((file, line, one))
            elif one.operands[0] == LINE:
                line = one.operands[1]
            elif one.operands[0] == FILE:
                file = self.names.get(one.operands[1], "?")
        return found


#: A .pch: the sizes of ilsy, ilgl, ilex and ilin, the end of the four, and the place of the first of them, ilex.
PCH_SIZES, PCH_END, PCH_STREAMS = 0x28, 0x50, 0x3F4
IN_HEADER = 1                           # flag of a record: the tuples stand in the .pch


NAMED = re.compile(rb"(?=((?:.[\x80-\xff]..|.[\x00-\x7f]))\x00([!-~][ -~]*)\x00)", re.S)
SOURCE_FILE = re.compile(rb"\x12(.[\x80-\xff]..|.[\x00-\x7f])([A-Za-z]:\\[ -~]*)\x00", re.S)


def _symbols(gl: bytes) -> dict[int, list[tuple[str, int]]]:
    """Names and the ends of the names by handle: `<handle> 00 <name> 00`, and `12 <handle> <path> 00` for source files.
    ilgl is searched for them, so bytes in the middle of a record can look like one. Such names are short, the longest
    comes first."""
    found: dict[int, list[tuple[str, int]]] = {}
    for pattern in (NAMED, SOURCE_FILE):
        for match in pattern.finditer(gl):
            found.setdefault(Reader(match[1], 0, "msvc6-sp3").handle(), []).append((match[2].decode("latin-1"), match.end(2) + 1))
    return {handle: sorted(names, key=lambda one: -len(one[0])) for handle, names in found.items()}


def _record(reader: Reader, start: int, in_header: bool) -> tuple[int, int] | None:
    """Cost and flags of the function whose record is read from behind its name, if its tuples stand at `start`. The
    record: the code of the type that it returns, a byte for the storage, the size of that type, flags of the symbol,
    a number; then the place in ilex, that in ilsy, the cost, the flags of the function. A class that is returned in
    memory counts as a pointer, a plain structure as itself, and its size stands only here, never behind the code."""
    reader.code()
    reader.byte()
    reader.number()
    if (symbol := reader.handle()) & 0x200 or symbol & 0xC == 0xC:
        raise Desync(f"the record that ends at {reader.at:#x} has more fields: flags {symbol:#x}")
    reader.number()
    place, _, cost, flags = reader.number(), reader.number(), reader.short(), reader.handle()
    return (cost, flags) if place == start and bool(flags & IN_HEADER) == in_header else None


def _function(gl: bytes, names: list[tuple[str, int]], compiler: str, start: int, in_header: bool) -> tuple[str | None, int | None, int]:
    """Name, cost and flags of the function whose tuples stand at `start`, from the one of its names whose record gives
    that place. Without one, nothing uses the function, unless a decorated name shows that its record was misread."""
    for name, end in names:
        try:
            if record := _record(Reader(gl, end, compiler), start, in_header):
                return name, *record
        except Desync:
            if name.startswith("?"):
                raise
    return next((name for name, _ in names if name.startswith("?")), None), None, 0


def _split(pch: bytes) -> tuple[bytes, bytes]:
    """ilex, up to its end, and ilgl of a precompiled header."""
    sy, gl, ex, in_ = struct.unpack_from("<4I", pch, PCH_SIZES)
    end = PCH_STREAMS + ex
    if pch[:6] != b"VCPCH0" or struct.unpack_from("<I", pch, PCH_END)[0] != end + sy + gl + in_:
        raise Desync("the precompiled header is not laid out as it should be")
    return pch[:end], pch[end + sy:end + sy + gl]


def _bodies(ex: bytes, start: int, known: Formats, compiler: str) -> list[Body]:
    reader, bodies = Reader(ex, start, compiler), []
    while reader.at < len(ex):
        one = read_tuple(reader, known)
        if one.opcode == INFO and one.operands[0] == BODY:
            bodies.append(Body(one.at))
        if one.opcode == END_OF_UNIT and reader.at == len(ex):
            break
        if bodies:
            bodies[-1].tuples.append(one)
        elif one.opcode != INFO:
            raise Desync(f"opcode {one.opcode:#x} at {one.at:#x} belongs to no function")
    return bodies


def read(folder: Path, compiler: str, dll: str, pch: Path | None) -> Unit:
    """The unit's own functions, and then those of its precompiled header."""
    ex, gl = (folder / "ilex").read_bytes(), (folder / "ilgl").read_bytes()
    known, own, others, found = formats(compiler, dll), _symbols(gl), {}, []
    if pch:
        header, symbols = _split(pch.read_bytes())
        others = _symbols(symbols)
        parts = [(ex, 0, False), (header, PCH_STREAMS, True)]
    elif ex[:2] == b"\x5b\x80":
        parts = [(ex, struct.unpack_from("<I", ex, 2)[0], False)]
    else:
        raise Desync("ilex does not begin with the place of its first tuple")
    for data, start, in_header in parts:
        for body in _bodies(data, start, known, compiler):
            head = next(one for one in body.counted if one.opcode != OPEN)
            if head.opcode != FUNCTION:
                raise Desync(f"the function at {body.start:#x} does not begin with its symbol")
            body.name, body.stored, body.flags = _function(gl, own.get(head.operands[0][1], []), compiler, body.start, in_header)
            found.append(body)
    return Unit(found, {handle: names[0][0] for handle, names in (others | own).items()}, known)


def of(unit: str) -> Unit:
    """What the first pass wrote for a unit, as its source stands."""
    row = sources()[unit]
    try:
        return read(shim.capture(unit), row.compiler, "C1.DLL" if row.path.suffix.lower() == ".c" else "C1XX.DLL",
                    cc.header_of(cc.flags_of(unit), "/Yu") or cc.header_of(cc.flags_of(unit), "/Yc"))
    except Desync as error:
        raise SystemExit(f"[vc6] {unit}: {error}") from None


@cache
def opcodes() -> dict[int, str]:
    return {int(row["opcode"], 16): row["name"] for row in tsv.read(places.CONFIG / "tuples.tsv")}


def opcode(one: Tuple) -> str:
    return opcodes().get(one.opcode, f"{one.opcode:02x}")


# ---------------------------------------------------------------- commands
def chosen(unit: Unit, selector: str | None) -> list[Body]:
    """The functions that a selector of `homm4 sema` means; without one, all that the second pass knows."""
    meant = function.selects(selector) if selector else lambda name: True
    found = [body for body in unit.bodies if body.name and (meant(body.name) or meant("_" + body.name))]
    if not found:
        raise SystemExit(f"[vc6] the unit has no function {selector}")
    return found


def code_line(file: str, line: int) -> str:
    """A line of a source file that the compiler knows under its C: name."""
    folder, _, leaf = file.replace("\\", "/").rpartition("/")
    for name, place in wine.links().items():
        if (folder + "/").lower().startswith(f"c:/{name}/".lower()):
            path = cc.entries(place / folder[len(name) + 4:]).get(leaf.lower())
            text = path.read_text("latin-1").splitlines() if path else []
            return text[line - 1].strip() if 0 < line <= len(text) else ""
    return ""


def by_line(unit: Unit, body: Body) -> list[tuple[str, int, list[Tuple]]]:
    """The counted tuples in groups of one source line, in their order."""
    return [(file, line, [one for _, _, one in group]) for (file, line), group
            in groupby(unit.lines(body), key=lambda row: row[:2])]


def show_tuples(args: argparse.Namespace) -> int:
    unit = of(args.unit)
    for body in chosen(unit, args.function):
        print(f"[il {body.name}: {len(body.counted)} tuples]")
        for file, line, group in by_line(unit, body):
            print(f"{file.rsplit(chr(92), 1)[-1]}:{line} | {code_line(file, line)}")
            for one in group:
                print(f"    {opcode(one):<10} " + "  ".join(_operand(unit, value) for value in one.operands))
    return 0


def _operand(unit: Unit, value: object) -> str:
    if not isinstance(value, tuple):
        return str(value)
    if value[0] == "symbol":
        return unit.names.get(value[1], f"#{value[1]}")
    if value[0] == "type":
        kinds = {0: "void", 1: "int", 2: "unsigned", 3: "pointer", 5: "float", 6: "struct", 7: "function", 10: "long double"}
        return f"{kinds.get(value[2], value[2])}:{value[3]}"
    return str(value)


def show_costs(args: argparse.Namespace) -> int:
    """The cost of each function, and whether calls to it can be inlined at all."""
    unit = of(args.unit)
    for body in chosen(unit, args.function):
        kept = "" if body.flags & 0x40 else "    not kept for inlining"
        print(f"{body.stored:>6}  {body.name}{kept}")
        if args.lines:
            for file, line, group in by_line(unit, body):
                print(f"{len(group):>12}  {file.rsplit(chr(92), 1)[-1]}:{line} | {code_line(file, line)}")
    return 0


def enter_costs(args: argparse.Namespace) -> int:
    """The costs of the inline functions that these units see, into the table of `homm4 inlines`."""
    if len(args.unit) > 12:
        raise SystemExit("[vc6] at most 12 units at once: the largest ones see nearly every header")
    found = defaultdict(set)
    for name in args.unit:
        unit = of(name)
        for body in unit.bodies:
            if body.stored and (lines := by_line(unit, body)):
                file, line, _ = lines[0]
                found[file.replace("\\", "/").rpartition("/")[2].lower(), line].add(body.stored)
    print(f"[{inlines.enter_costs(found)} rows have a cost]")
    return 0
