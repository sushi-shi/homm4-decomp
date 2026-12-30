"""homm4.core.exact_link - what the exact link writes: the copies of the objects with the decisions in them, and the copy of LINK.

    an object of the compiler               its copy for the exact link
    | .text a | .text b | .text c |         | .text c | .text a | .text b |     order.tsv: `c` stands in front in the original
    |  lines 0   lines 0   lines 0 |        |  lines 0   0xFF00    lines 0 |     fold.tsv: of the functions equal to `a`, this one stays
    |                              |        |  0xFFFF, 0xFFFE, ...         |     turn.tsv: these stand in front of all others, in this order
    |  checksum of each            |        |  the number of checksum.tsv  |     checksum.tsv: what has the same number becomes one
    | ??_R3: attributes 5          |        | ??_R3: attributes 1          |     mark.tsv: one dword of the object's data
    | .bss  `a` at 0, `b` at 8     |        | .bss  `b` at 0, `a` at 4     |     bss.tsv: the offsets of the uninitialized variables

    LINK.EXE                                its copy
    | .text  call qsort           |         | .text  call .exact           |
    | .rdata | .data |                      | .rdata | .data | .exact: qsort, then the functions with 0xFF00 lines or more go first |

No code and no string of an object changes, and no byte of the original is in the tables: they hold names and numbers. The
tables lie in one folder, which the caller names. Everything that makes this link uses this file, so two such links cannot differ.
"""
from __future__ import annotations

import hashlib
import re
import struct
from collections import Counter, defaultdict
from pathlib import Path
from typing import NamedTuple

from homm4.core import coff, tsv

KINDS = ("fold", "checksum", "text", "data", "bss", "mark")
FOLD, CHECKSUMS, ORDER, MARKS = "fold.tsv", "checksum.tsv", "order.tsv", "mark.tsv"
TURNS = "turn.tsv"                              # of the kind `fold`; missing where nobody needs it
VARIABLES = "bss.tsv"                           # missing where nobody needs it, too
OWN, COMMON = ".bss", "common"                  # its two sections: the unit's own variables, and what LINK places behind all objects
WHOLE = "-"                                     # its name for the unit's own variables as a whole: the place is their length
SHOWN = 40                                      # lines about doubts
PARTS = ("mspdb60.dll", "msobj10.dll", "cvtres.exe")    # what LINK.EXE loads and starts
#: Where LINK 6.00.8447 compares two functions for its sort, in the file, and what stands there. It tells the version and stays.
COMPARE, LENGTH = 0x337F0, 144
COMPARE_SHA256 = "1146ab8302aec6067f6d6261c2629f97a543eceaa66f4a99918ac063bc68d183"
#: Where it calls `qsort` with its list of functions, and that call.
SORT, CALL = 0x336CB, bytes.fromhex("ff15d8114000")
#: Ours, in a section of its own behind LINK's three; SORT calls it in the place of `qsort`:
#:     qsort(list, number, 4, LINK's comparison)        the sort as LINK has it
#:     for each function of the list, from the front:   it changes places with the one in front of it as long as that one has a lower
#:                                                      rank and the comparison calls the two equal
#: The rank is the number of lines of the function's section from MARK on, and 0 below that. So the functions with a rank stand in
#: front of the others of their length and relocations, the highest first, and every other order is the sort's.
AFTER_SORT = bytes.fromhex(
    "ff742410ff742410ff742410ff742410ff15d811400083c410"        # push the four arguments again, call qsort
    "535657558b6c2414bf01000000"                                # ebp: the list; edi = 1
    "3b7c2418733c89fe"                                          # each: while edi < number: esi = edi
    "85f674338d5cb5008b03e83000000050"                          # down: while esi: ebx = &list[esi]; push rank(*ebx)
    "8b43fce8270000005939c8731a"                                # if rank(ebx[-1]) >= that: next
    "538d43fc50ff54242883c40885c0750a"                          # if comparison(&ebx[-1], ebx): next
    "8b038743fc89034eebc947ebbe"                                # change places; --esi, down; next: ++edi, each
    "5d5f5e5bc3"
    "85c074148b401c85c0740d0fb740263d00ff0000730231c0c3")       # rank
ROOM = 0x1000                                   # of that section, in the file and in memory
MARK, FIRST = 0xFF00, 0xFFFF                    # the rank of fold.tsv, and the first one of turn.tsv
RUNTIME = ("libcmt", "libcpmt")                 # the libraries that have several equal functions of their own,
VENDORS = ("haw32m", "shmfc", "ot701")          # and those of them that the build makes: SmartHeap, its part for MFC, the staged Toolkit
INITIALIZER = "_$E"                             # of a variable: LINK never merges these
CHECKSUM = 8                                    # its offset in what the symbol of a section says of it
ASSOCIATIVE = 5                                 # a section that LINK takes only behind another one: the exception parts of a function
LINES_AT, LINES = 28, 34                        # the offsets of the place and the number of the lines in the header of a section
ATTRIBUTES = 4                                  # their offset in ??_R3
#: The number behind the path of a source in the name of an unnamed namespace: ?%C:\\Work\\game\\x.cpp1234@
UNNAMED = re.compile(r"(\?%[^@]*?\.[a-z]+)\d+@", re.I)


def plain(name: str) -> str:
    """The name without what changes from build to build: the number behind the source's
    path in an unnamed namespace, `?%C:\\Work\\game\\x.cpp1234@`, and the case of that path."""
    return UNNAMED.sub(lambda match: match[1].lower() + "@", name)


def linker(stock: bytes) -> bytes:
    """LINK.EXE with AFTER_SORT in a fourth section, and the call of it where LINK calls `qsort` for its functions."""
    data = bytearray(stock)
    header = struct.unpack_from("<I", data, 0x3C)[0]
    count, optional = (struct.unpack_from("<H", data, header + at)[0] for at in (6, 20))
    slot, size = header + 24 + optional + 40 * count, header + 24 + 56          # the next section's header; the size of the image
    if (hashlib.sha256(data[COMPARE:COMPARE + LENGTH]).hexdigest() != COMPARE_SHA256 or data[SORT:SORT + len(CALL)] != CALL
            or any(data[slot:slot + 40])):
        raise SystemExit("[exact] this LINK.EXE is not version 6.00.8447")
    image = struct.unpack_from("<I", data, size)[0]
    data += bytes(-len(data) % ROOM)
    struct.pack_into("<8sIIIIIIHHI", data, slot, b".exact", len(AFTER_SORT), image, ROOM, len(data), 0, 0, 0, 0, 0x60000020)
    struct.pack_into("<H", data, header + 6, count + 1)
    struct.pack_into("<I", data, size, image + ROOM)
    data[SORT:SORT + len(CALL)] = b"\xE8" + struct.pack("<i", image - (SORT + 5)) + b"\x90"        # file offset and address agree in .text
    return bytes(data) + AFTER_SORT.ljust(ROOM, b"\xCC")


class Doubts:
    """What the tables say and the objects do not bear out: shown behind the link, since every change of a source can bring one."""

    def __init__(self):
        self.lines: list[str] = []
        self.units: Counter[str] = Counter()

    def add(self, what: str, table: str, unit: str, name: str) -> None:
        self.units[unit] += 1
        self.lines.append(f"{what}: {table} {unit} {name}")

    def show(self, advice: str) -> None:
        for line in self.lines[:SHOWN]:
            print(f"[exact] {line}")
        if self.lines:
            print(f"[exact] {len(self.lines)} decisions are in doubt, " + ", ".join(f"{unit} {n}" for unit, n in self.units.most_common(20))
                  + f"{' ...' if len(self.units) > 20 else ''}; {advice}")


class Decisions(NamedTuple):
    """The tables, by unit; a member of the runtime's libraries is `libcmt/throw`."""
    ranks: dict[str, dict[str, int]]            # fold.tsv and turn.tsv: function -> its rank in front of its equals
    merged: dict[str, dict[str, int]]           # checksum.tsv: function -> its number
    moved: dict[str, list[dict[str, str]]]      # order.tsv: its rows, in their order
    attributes: dict[str, dict[str, int]]       # mark.tsv: ??_R3 -> the original's attributes
    variables: dict[str, list[dict[str, str]]]  # bss.tsv: its rows


def read(folder: Path, kinds: tuple[str, ...] = KINDS) -> Decisions:
    """The tables of a folder, with the kinds that are wanted."""
    ranks, merged, moved, attributes, variables = (defaultdict(kind) for kind in (dict, dict, list, dict, list))
    for row in tsv.read(folder / FOLD) if "fold" in kinds else ():
        ranks[row["unit"]][row["name"]] = MARK
    for number, row in enumerate(tsv.read(folder / TURNS)) if "fold" in kinds and (folder / TURNS).is_file() else ():
        if FIRST - number <= MARK:
            raise SystemExit(f"[exact] {TURNS} has more than {FIRST - MARK} rows")
        ranks[row["unit"]][row["name"]] = FIRST - number
    for row in tsv.read(folder / CHECKSUMS) if "checksum" in kinds else ():
        merged[row["unit"]][row["name"]] = int(row["rva"], 16)
    for row in tsv.read(folder / ORDER):
        if ("text" if row["section"] == ".text" else "data") in kinds:
            moved[row["unit"]].append(row)
    for row in tsv.read(folder / MARKS) if "mark" in kinds and (folder / MARKS).is_file() else ():
        attributes[row["unit"]][row["name"]] = int(row["original"])
    for row in tsv.read(folder / VARIABLES) if "bss" in kinds and (folder / VARIABLES).is_file() else ():
        variables[row["unit"]].append(row)
    return Decisions(ranks, merged, moved, attributes, variables)


def functions(object_: coff.Coff) -> list[tuple[int, coff.Symbol, tuple[int, int, int]]]:
    """(section, its first name, and what the section says of itself: checksum, number, kind) of each function in a section of its
    own, as LINK lists it. MFC names such sections `.text$AFX_CORE1` and the like."""
    names, records = {}, {}
    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.aux and symbol.name == object_.sections[symbol.section - 1].name:
            records[symbol.section] = struct.unpack_from("<IhB", symbol.aux, CHECKSUM)
        elif symbol.section > 0 and symbol.storage in (coff.EXTERNAL, coff.STATIC):
            names.setdefault(symbol.section, symbol)
    return [(number, names[number], records[number]) for number, section in enumerate(object_.sections, 1)
            if section.name.partition("$")[0] == ".text" and section.once and number in names and records[number][2] != ASSOCIATIVE
            and not names[number].name.startswith(INITIALIZER)]


def parts(object_: coff.Coff) -> tuple[list[tuple[int, str, str]], dict[int, int]]:
    """(number, section, first name) of the sections that LINK lays one behind the other, and which section another one belongs to: the
    exception parts and the frame of a function, which LINK takes only behind the function itself. The first name is the one that
    stands first in the section, which in a section of several variables is not always the first one in the table of names."""
    names, starts, owner = {}, {}, {}
    for symbol in object_.symbols:
        if symbol.section <= 0:
            continue
        section = object_.sections[symbol.section - 1]
        if symbol.name != section.name:
            if symbol.section not in starts or symbol.value < starts[symbol.section]:
                names[symbol.section], starts[symbol.section] = symbol.name, symbol.value
        elif section.once and symbol.aux:
            _, number, kind = struct.unpack_from("<IhB", symbol.aux, CHECKSUM)
            if kind == ASSOCIATIVE:
                owner[symbol.section] = number
    return [(number, section.name, plain(names.get(number, "-"))) for number, section in enumerate(object_.sections, 1)
            if number not in owner], owner


def reorder(unit: str, data: bytes, rows: list[dict[str, str]], doubts: Doubts) -> bytes:
    """An object with its sections in the order of the original."""
    object_ = coff.Coff.parse(data, unit)
    sections, owner = parts(object_)
    numbers, places, row_of = list(range(1, len(object_.sections) + 1)), {}, defaultdict(list)
    for number, *place in sections:
        places.setdefault(tuple(place), number)
        row_of[place[0]].append(number)                     # the sections of one name, as they stand in ours
    belongs = defaultdict(list)
    for number, parent in owner.items():
        belongs[parent].append(number)
    before, gone = {}, set()                                # what stands in front of a section among those of its name, in ours
    for (number, section, _), (last, other, _) in zip(sorted(sections, key=lambda part: part[1])[1:],
                                                      sorted(sections, key=lambda part: part[1])):
        before[number] = last if section == other else None
    for row in rows:
        moved, behind = (places.get((row["section"], name)) for name in (row["name"], row["behind"]))
        if moved is None or behind is None and row["behind"] != "-":
            doubts.add("stale, not in the object", ORDER, unit, row["name"] if moved is None else row["behind"])
            continue
        if before.get(moved) == behind and behind not in gone:          # what follows another one that moves is needed
            doubts.add("not needed, it stands there by itself", ORDER, unit, row["name"])
        block, last = [moved], places.get((row["section"], row.get("last") or row["name"]))
        if last is None or last < moved:
            doubts.add("stale, not in the object", ORDER, unit, row.get("last") or row["name"])
            continue
        if last != moved:                                   # everything of this name from `name` through `last`
            line = row_of[row["section"]]
            block = line[line.index(moved):line.index(last) + 1]
        for moved in block:                                 # one behind the other, as a row for each would do it
            gone.add(moved)
            together = [moved, *sorted(belongs[moved])]
            numbers = [number for number in numbers if number not in together]
            at = max(map(numbers.index, (behind, *belongs[behind]))) + 1 if behind else 0
            numbers[at:at] = together
            behind = moved
    new = {old: at for at, old in enumerate(numbers, 1)}
    object_.sections = [object_.sections[number - 1] for number in numbers]
    for symbol in object_.symbols:
        if symbol.section > 0:
            if symbol.section in owner and symbol.aux and symbol.storage == coff.STATIC:
                aux = bytearray(symbol.aux)
                struct.pack_into("<h", aux, CHECKSUM + 4, new[owner[symbol.section]])
                symbol.aux = bytes(aux)
            symbol.section = new[symbol.section]
    return object_.write()


def own_variables(object_: coff.Coff) -> tuple[int, dict[str, coff.Symbol]]:
    """The section where the compiler put the unit's own uninitialized variables, 0 if there is none, and the variables by offset. The
    static members of templates have a section each, and the variables of inline functions are common."""
    number = next((number for number, section in enumerate(object_.sections, 1)
                   if section.flags & coff.UNINITIALIZED and not section.once), 0)
    return number, {plain(symbol.name): symbol for symbol in object_.defined(number)} if number else {}


def common_variables(object_: coff.Coff) -> dict[str, coff.Symbol]:
    """The common variables of an object, in the order of its table of names. LINK places those of all objects behind the sections, and
    what it meets first comes last."""
    return {plain(symbol.name): symbol for symbol in object_.symbols if symbol.common}


def placed(unit: str, data: bytes, rows: list[dict[str, str]], doubts: Doubts) -> bytes:
    """An object with its uninitialized variables where the original has them. The compiler refers to each variable by its own symbol, so
    the offset of the symbol is all that says where it stands. What has no row keeps its offset."""
    object_ = coff.Coff.parse(data, unit)
    (number, own), common = own_variables(object_), common_variables(object_)
    ours = {(OWN, name): symbol.value for name, symbol in own.items()}
    ours |= {(COMMON, name): at for at, name in enumerate(common)}
    ours |= {(OWN, WHOLE): object_.sections[number - 1].size} if number else {}
    told_ = {(row["section"], row["name"]) for row in rows}
    line = [name for name in common if (COMMON, name) not in told_]
    for row in sorted(rows, key=lambda row: int(row["place"], 0)):
        name, place, was = row["name"], int(row["place"], 0), ours.get((row["section"], row["name"]))
        if was is None:
            doubts.add("stale, not in the object", VARIABLES, unit, name)
            continue
        if was != int(row["was"], 0):
            doubts.add(f"stale, ours has it at {was:#x} now and not at {row['was']}", VARIABLES, unit, name)
        if row["section"] == COMMON:
            line.insert(place, name)
        elif name == WHOLE:
            object_.sections[number - 1].size = place
        else:
            own[name].value = place
    slots = iter([common[name] for name in line])               # they change places among each other, and no other symbol moves
    object_.symbols = [next(slots) if symbol.common else symbol for symbol in object_.symbols]
    return object_.write()


def marked(unit: str, data: bytes, attributes: dict[str, int], doubts: Doubts) -> bytes:
    """An object with the original's attributes in these ??_R3: a byte of its data, where the others change numbers of its tables."""
    out, object_ = bytearray(data), coff.Coff.parse(data, unit)
    start = 20 + struct.unpack_from("<H", data, 16)[0]
    found = {symbol.name: symbol for symbol in object_.symbols if symbol.section > 0 and symbol.name in attributes}
    for name in sorted(attributes.keys() - found.keys()):
        doubts.add("stale, not in the object", MARKS, unit, name)
    for name, symbol in found.items():
        raw = struct.unpack_from("<I", data, start + 40 * (symbol.section - 1) + 20)[0]
        struct.pack_into("<I", out, raw + symbol.value + ATTRIBUTES, attributes[name])
    return bytes(out)


def told(unit: str, data: bytes, ranks: dict[str, int], merged: dict[str, int], doubts: Doubts) -> bytes:
    """An object with the decisions about its functions in its tables: the rank as the number of lines, and the checksums."""
    out, object_ = bytearray(data), coff.Coff.parse(data, unit)
    numbers = {plain(symbol.name): number for number, symbol, _ in reversed(functions(object_))}
    for table, names in ((FOLD, set(ranks)), (CHECKSUMS, set(merged))):
        for name in sorted(names - numbers.keys()):
            doubts.add("stale, not in the object", table, unit, name)
    start = 20 + struct.unpack_from("<H", data, 16)[0]
    for name in ranks.keys() & numbers.keys():
        header = start + 40 * (numbers[name] - 1)
        struct.pack_into("<I", out, header + LINES_AT, 0)
        struct.pack_into("<H", out, header + LINES, ranks[name])
    table, at = struct.unpack_from("<I", data, 8)[0], 0
    records = {numbers[name]: checksum for name, checksum in merged.items() if name in numbers}
    for symbol in object_.symbols:
        if symbol.section in records and symbol.aux and symbol.name == object_.sections[symbol.section - 1].name:
            struct.pack_into("<I", out, table + 18 * (at + 1) + CHECKSUM, records[symbol.section])
        at += 1 + len(symbol.aux) // 18
    return bytes(out)


def changed(unit: str, data: bytes, decisions: Decisions, doubts: Doubts) -> bytes | None:
    """The copy of a unit's object that LINK reads, or nothing if no table names the unit."""
    if not any(unit in table for table in decisions):
        return None
    data = marked(unit, data, decisions.attributes[unit], doubts) if unit in decisions.attributes else data
    data = reorder(unit, data, decisions.moved[unit], doubts) if unit in decisions.moved else data
    data = placed(unit, data, decisions.variables[unit], doubts) if unit in decisions.variables else data
    return told(unit, data, decisions.ranks.get(unit, {}), decisions.merged.get(unit, {}), doubts)


def library(name: str, path: Path, decisions: Decisions, doubts: Doubts) -> bytes:
    """A library of the runtime (`libcmt`) with the choices among equal functions in its members."""
    data, members = bytearray(path.read_bytes()), {member.partition(".")[0]: body for member, body in coff.members(path)}
    for unit, ranks in decisions.ranks.items():
        library_, _, member = unit.partition("/")
        if member and library_ == name:
            if member not in members:
                doubts.add("the library has no such object", FOLD, unit, " ".join(sorted(ranks)))
                continue
            at = data.index(members[member])
            data[at:at + len(members[member])] = told(unit, members[member], ranks, {}, doubts)
    return bytes(data)
