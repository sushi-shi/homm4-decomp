"""homm4 link --exact [KINDS] - our objects, linked with what only chance decided in the original: the byte-identical executable.

`homm4 link` is the stock LINK with our objects as they are. This link tells a copy of LINK what the source cannot say: which of several
equal functions it kept, and where the compiler's memory happened to lie when it wrote an object. Its tables are the list of that.
Structure that is recovered goes into the source and shortens them; a line that only fits the bytes belongs here, not into the source.

    build/link/*                  the objects, libraries and resources of the last `homm4 link`
        |  a copy of each object that a decision is about, with other numbers in its tables; all others are links
    build/link/exact/            and a copy of LINK.EXE that can read one of them
        |  LINK merges, lays out, pads and fills in the addresses
    build/link/exact/heroes4.exe     `homm4 link-diff --image build/link/exact` compares it with the original

This step takes no byte from the original; the stand-ins for SmartHeap and Miles that `homm4 link` cuts out of it are in both images.
What the copies have otherwise is only in the tables of the objects:

    fold        LINK keeps one of several equal functions: the first one of a list that it sorts by length and number of relocations.
                The sort is not stable, so one function more or fewer anywhere in the program changes the choice everywhere. Where
                that first one is not the copy that the original kept (config/exact/fold.tsv), the section of the right copy gets
                MARK as its number of source lines, of which our objects have none. LINK's copy sorts as LINK does and then moves
                the marked functions in front of the others of their length; what has no row comes out as in `homm4 link`.
                To drop it: every function that LINK saw in the original and dropped (docs/reference/linked-objects.md)
    checksum    LINK merges equal functions only if the compiler wrote the same checksum for them, and for an adjustor that depends on
                the one behind it in the object. The adjustors of config/exact/checksum.tsv get their place in the original as checksum:
                one place, one number.
                To drop it: the order of the adjustors in adventure_ai, actor and their neighbours, which follows from where the compiler
                had the classes in its memory (docs/matching/README.md)
    text        LINK lays the sections of an object as they stand in it. Those functions that stand elsewhere in the original go behind
                another one of the same object (config/exact/order.tsv), with their exception parts; a row moves a whole block of
                functions that stand side by side in ours and there.
                To drop it: the source of the unit. A function of its own stands where it is defined, an inline one where the unit first
                needs it.
    data        The same for strings, tables, type information and the records of the exceptions.
                To drop it: mostly the same reasons, since these follow the functions that need them
    mark        This kind changes a byte of an object and no order. Of the classes of a unit that have a base twice the compiler calls
                at most one ambiguous in its ??_R3, the one whose record lay lowest in its memory. Where our object has the mark on
                another class than the original (config/exact/mark.tsv), the copy gets the original's attributes.
                To drop it: nothing in the source says it; the place of the memory is chance (docs/matching/README.md)

docs/todos/order-of-sections.md has the last two by unit, with what stands in front there and in ours. docs/reference/exact-link.md says
more.
"""
from __future__ import annotations

import hashlib
import shutil
import struct
import time
from bisect import bisect_right
from collections import Counter, defaultdict
from collections.abc import Iterator
from contextlib import contextmanager
from operator import itemgetter
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build import chosen, exact_page, link_diff, marks, merged, vendor
from homm4.build.link import name_source, stale
from homm4.build.beside import Beside
from homm4.build.laid import Laid
from homm4.census.link_order import in_order
from homm4.compare.order import THUNK
from homm4.compile import cc
from homm4.compile.claims import CLAIMS
from homm4.core import coff, tables, tsv, wine
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC, find_ci, sources, toolchain

KINDS = ("fold", "checksum", "text", "data", "mark")
SHOWN = 40                                      # lines about doubts
LIMIT = 1800                                    # seconds, as in homm4.build.link
PARTS = ("mspdb60.dll", "msobj10.dll", "cvtres.exe")    # what LINK.EXE loads and starts
FOLDER = ROOT / "build/link/exact"
FOLD = ROOT / "config/exact/fold.tsv"
CHECKSUMS = ROOT / "config/exact/checksum.tsv"
HEAD = ("GENERATED: `homm4 link --exact --write` makes it again. What the exact link tells LINK, and no other step reads it "
        "(homm4.build.exact).\n")
FOLD_HEAD = HEAD + """Which one of several equal functions the original kept, where the stock LINK keeps another one of ours: rva is
its place there, unit and name are the copy of ours. A choice that LINK makes right by itself has no row."""
ORDER = ROOT / "config/exact/order.tsv"
ORDER_HEAD = HEAD + """What stands at another place inside its object than in the original, by blocks: sections that stand side by
side in ours and in the original, in the same order. rva is the place of the first one there. The block from `name` through `last`
(empty for a block of one) goes behind `behind`, - for the front, row by row. In ours it stands behind `was`."""
CHECKSUM_HEAD = HEAD + "The functions at the places where LINK merges more or less of ours than in the original: rva is the place there."
MARKS = ROOT / "config/exact/mark.tsv"
MARK_HEAD = HEAD + """The descriptors (??_R3) whose attributes in our object are not the original's: this kind changes a byte in the copy of
the object, no order. rva is the place in the original, ours and original are the attributes: 5 calls a base ambiguous, 1 does not."""
#: Where LINK 6.00.8447 compares two functions for its sort, in the file, and what stands there. It tells the version and stays.
COMPARE, LENGTH = 0x337F0, 144
COMPARE_SHA256 = "1146ab8302aec6067f6d6261c2629f97a543eceaa66f4a99918ac063bc68d183"
#: Where it calls `qsort` with its list of functions, and that call.
SORT, CALL = 0x336CB, bytes.fromhex("ff15d8114000")
#: Ours, in a section of its own behind LINK's three; SORT calls it in the place of `qsort`:
#:     qsort(list, number, 4, LINK's comparison)        the sort as LINK has it
#:     for each function of the list, from the front:   if its section has MARK lines, it changes places with the one in front of it
#:                                                      as long as that one has no MARK and the comparison calls the two equal
#: So the marked ones stand in front of the others of their length and relocations, and every other order is the sort's.
AFTER_SORT = bytes.fromhex(
    "ff742410ff742410ff742410ff742410ff15d811400083c410535657558b6c2414bf010000003b7c2418733a89fe85f674318d5cb5008b03e82e000000"
    "75248b43fce824000000741a538d43fc50ff54242883c40885c0750a8b038743fc89034eebcb47ebc05d5f5e5bc385c0740d8b401c85c0740666837826"
    "ffc340c3")
ROOM = 0x1000                                   # of that section, in the file and in memory
MARK = 0xFFFF
RUNTIME = ("libcmt", "libcpmt")
SMARTHEAP = "haw32m"
INITIALIZER = "_$E"                             # of a variable: LINK never merges these
CHECKSUM = 8                                    # its offset in what the symbol of a section says of it
LINES_AT, LINES = 28, 34                        # the offsets of the place and the number of the lines in the header of a section


Key = tuple[str, str]                           # the unit of a static or `-`, and the name as in symbol_names.tsv


class Entry(NamedTuple):
    """A function in a section of its own, as LINK lists it."""
    unit: str
    section: int                                # from 1
    name: str                                   # as in symbol_names.tsv
    static: bool
    own: tuple                                  # what must agree with another one: the flags, the kind, the checksum, the bytes
    refers: tuple[tuple[int, str, str], ...]    # (offset, and the key of what stands there)


def linker() -> bytes:
    """LINK.EXE with AFTER_SORT in a fourth section, and the call of it where LINK calls `qsort` for its functions."""
    data = bytearray(find_ci(toolchain(SPEC["toolchain"]["default"]) / "bin", "link.exe").read_bytes())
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


def key_of(unit: str, symbol: coff.Symbol) -> Key:
    if symbol.storage == coff.WEAK:             # a deleting destructor for arrays, which nobody has written: LINK takes the usual one
        return "-", model.plain(symbol.name.replace("??_E", "??_G", 1))
    return "-" if symbol.storage == coff.EXTERNAL else unit, model.plain(symbol.name)


def entries(unit: str, object_: coff.Coff) -> list[Entry]:
    names, records, found = {}, {}, []
    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.name == ".text" and symbol.aux:
            records[symbol.section] = struct.unpack_from("<IhB", symbol.aux, CHECKSUM)
        elif symbol.section > 0 and symbol.storage in (coff.EXTERNAL, coff.STATIC):
            names.setdefault(symbol.section, symbol)
    for number, section in enumerate(object_.sections, 1):
        if section.name != ".text" or not section.once or number not in names or names[number].name.startswith(INITIALIZER):
            continue
        static, (checksum, _, kind) = names[number].storage == coff.STATIC, records[number]
        refers = tuple((fixup.offset, *key_of(unit, fixup.symbol)) for fixup in section.relocations)
        found.append(Entry(unit, number, model.plain(names[number].name), static,
                           (section.flags, 0 if static else kind, checksum, section.data), refers))
    return found


@contextmanager
def timed(what: str) -> Iterator[None]:
    start = time.monotonic()
    yield
    print(f"[exact] {what}: {time.monotonic() - start:.0f} s", flush=True)


def runtime() -> dict[str, Path]:
    """The libraries that have several equal functions of their own: Microsoft's, and SmartHeap, which `homm4 link` builds."""
    found = {name: find_ci(toolchain(SPEC["toolchain"]["default"]) / "lib", f"{name}.lib") for name in RUNTIME}
    return found | ({path.stem: path} if (path := FOLDER.parent / f"{SMARTHEAP}.lib").is_file() else {})


def objects(images: link_diff.Images) -> Iterator[tuple[str, coff.Coff]]:
    """What LINK reads: the units, and `libcmt/throw` for a member of the runtime's libraries that it loaded."""
    for unit in tables.link_order():
        if unit.unit in sources() and unit.lib == "-":
            yield unit.unit, coff.Coff.read(cc.BASE / f"{unit.unit}.obj")
    loaded, names = ({(symbol.library.lower(), getattr(symbol, what)) for symbol in images.symbols} for what in ("object", "name"))
    for library, path in runtime().items():
        for name, body in coff.members(path):
            object_, short = coff.Coff.parse(body, name), name.removesuffix(".obj")
            own = [symbol.name for symbol in object_.symbols if symbol.section > 0 and symbol.storage == coff.EXTERNAL]
            if (library, short) in loaded or own and all((library, other) in names for other in own):      # all merged into others
                yield f"{library}/{short}", object_


def stands_in(unit: str, rva: int) -> bool:
    """Whether the original's function there can be one of this object."""
    library, _, name = unit.rpartition("/")
    return tables.unit_of(rva) == ("runtime" if library in RUNTIME else name)


def table_slots(images: link_diff.Images) -> dict[Key, int]:
    """Where the original has a function by the slots of the virtual tables in our objects: slot for slot the table there leads to it.
    An image cannot say this of two functions that it merged, an object can. Left out is what two tables send to two places."""
    there = {row["name"]: int(row["rva"], 16) for row in tsv.read(images.named) if row["name"].startswith("??_7")}
    found = defaultdict(set)
    for unit, object_ in objects(images):
        for symbol in object_.symbols:
            if symbol.section > 0 and symbol.name in there:
                for fixup in object_.sections[symbol.section - 1].relocations:
                    if fixup.offset >= symbol.value:
                        rva = images.theirs.dword(there[symbol.name] + fixup.offset - symbol.value) - images.theirs.base
                        if images.theirs.in_text(rva):
                            found[key_of(unit, fixup.symbol)].add(rva)
    return {key: min(places) for key, places in found.items() if len(places) == 1}


def original_places(images: link_diff.Images) -> tuple[dict[Key, int], dict[Key, int], set[int]]:
    """Where the original has each function: by our tables of names, then what only the virtual tables of the last `homm4 link` say, since
    a slot of ours leads to the same function there, then the same by the tables in the objects, for what that image merged. And the
    places of all that is one in one image and several in the other."""
    known = {(row["scope"], model.plain(row["name"])): int(row["rva"], 16) for row in tsv.read(model.OUTPUT)
             if row["kind"] in ("function", "fold")}
    there, here = defaultdict(set), defaultdict(set)
    for original, ours in merged.slots(images):
        there[ours].add(original)
        here[original].add(ours)
    wrong = {rva for rva, places in here.items() if len(places) > 1}
    wrong |= {rva for places in there.values() if len(places) > 1 for rva in places}
    shown = {}
    for symbol in images.symbols:
        key = symbol.object if symbol.static else "-", model.plain(symbol.name)
        if symbol.function and key not in known and len(there[symbol.rva]) == 1:
            shown[key], = there[symbol.rva]
    for key, rva in table_slots(images).items():
        if key not in known:
            shown.setdefault(key, rva)
    return known, shown, wrong


def longest_row(places: dict[int, dict[int, bool]]) -> dict[int, int]:
    """Each place with the sections that can stand there, and whether our tables have the name -> one section for as many places as
    possible, all in rising order; of rows of one length the one with the most names of the tables."""
    size = max((section for choice in places.values() for section in choice), default=0) + 1
    best: list[tuple] = [(0, 0, None)] * (size + 1)         # a tree of the best rows that end in front of a section: (length, names, row)
    for rva in sorted(places):
        rows = []
        for section, named in places[rva].items():
            row, at = best[0], section
            while at > 0:
                row, at = max(row, best[at], key=itemgetter(0, 1)), at & (at - 1)
            rows.append((section, (row[0] + 1, row[1] + named, (rva, section, row[2]))))
        for section, row in rows:                           # behind the search, so no place comes twice into a row
            at = section + 1
            while at <= size:
                best[at] = max(best[at], row, key=itemgetter(0, 1))
                at += at & -at
    row, at = best[0], size
    while at > 0:
        row, at = max(row, best[at], key=itemgetter(0, 1)), at & (at - 1)
    found, step, behind = {}, row[2], size
    while step:                                             # from the back: the first copy that fits, where several do
        rva, _, step = step
        front = step[1] if step else -1
        found[rva] = behind = min((not named, section) for section, named in places[rva].items() if front < section < behind)[1]
    return found


def decide() -> tuple[list[tuple], list[tuple], dict[int, tuple[Entry, list[Entry]]]]:
    """The rows of fold.tsv, each function of the original that was several in our objects, or to which another one of ours is equal as far
    as LINK can see; and those of checksum.tsv, all functions at the places where LINK merged more or less than in the original, unless the
    objects of today are right there: the last `homm4 link` can be older than they are. For `needed`: each row's copy with all that
    are equal to it."""
    images = link_diff.Images(FOLDER.parent)
    written, shown, wrong = original_places(images)
    known: dict[Key, object] = shown | written          # later also the first of its equals, for what has no place there

    def one(scope: str, name: str) -> object:
        return known.get((scope, name), known.get(("-", name), (scope, name)))

    everything: dict[Key, Entry] = {}
    for unit, object_ in objects(images):
        for entry in entries(unit, object_):
            everything.setdefault((unit if entry.static else "-", entry.name), entry)       # LINK takes the first of a name
    places = {key: place for key in everything if isinstance(place := one(*key), int)}
    while True:                                 # until nothing more becomes equal by what it calls
        like, learned = defaultdict(list), False
        for key, entry in everything.items():
            like[entry.own, tuple((offset, one(*target)) for offset, *target in entry.refers)].append(key)
        for equal in like.values():
            first = min((places[key] for key in equal if key in places), default=equal[0])
            for key in equal:
                if key not in places and one(*key) != first:
                    known[key], learned = first, True
        if not learned:
            break
    at = defaultdict(list)
    for key, entry in everything.items():
        at[one(*key)].append((key not in written and (entry.unit, entry.name) not in written, entry))
    alone = defaultdict(list)                   # what no other is equal to: (section, place)
    for rva, equal in at.items():
        if isinstance(rva, int) and len(equal) == 1 and stands_in((entry := equal[0][1]).unit, rva):
            alone[entry.unit].append((entry.section, rva))

    def strange(entry: Entry, rva: int) -> tuple[int, int]:
        """How many functions of its object stand on the other side of it there, and how far the next one is."""
        others = alone[entry.unit]
        return (sum((section < entry.section) != (other < rva) for section, other in others),
                min((abs(other - rva) for _, other in others), default=len(images.theirs.data)))

    #: Which copy the stock link kept of the runtime's functions, and the places there of what stands around it in ours.
    kept_by_stock, line = {}, sorted({(symbol.rva, model.plain(symbol.name), symbol.library.lower(), symbol.object)
                                      for symbol in images.symbols if symbol.function and symbol.library.lower() in RUNTIME})
    fixed = [(here, written["-", name]) for here, name, *_ in line if ("-", name) in written and len(at.get(written["-", name], ())) < 2]
    for here, name, library, object_ in line:
        after = bisect_right(fixed, (here, 0))
        low, high = fixed[after - 1][1] if after else 0, fixed[after][1] if after < len(fixed) else len(images.theirs.data)
        kept_by_stock[name] = f"{library}/{object_}", low, high

    def not_there(entry: Entry, rva: int) -> int:
        """For an object of the runtime in which nothing else stands: 0 if the stock link has this copy, and between the functions that
        surround the place there, 2 if it has it between others, 1 if it has another copy."""
        unit, low, high = kept_by_stock.get(entry.name, ("", 0, 0))
        return 1 if unit != entry.unit else 0 if low < rva < high else 2

    near = defaultdict(dict)                    # the unit of a place -> the place -> the copies that can stand there
    for rva, equal in at.items():
        if isinstance(rva, int) and len(equal) > 1 and (own := [pair for pair in equal if stands_in(pair[1].unit, rva)]):
            near[tables.unit_of(rva)][rva] = own
    fold, choices = [], {}
    for unit, there in near.items():
        row = {} if unit == "runtime" else longest_row({rva: {section: True} for section, rva in alone[unit]} | {
            rva: {entry.section: not unknown for unknown, entry in equal} for rva, equal in there.items()})
        for rva, equal in there.items():
            _, kept = min(equal, key=lambda pair: (row.get(rva) != pair[1].section, pair[0] and "/" not in pair[1].unit,    # the tables
                                                   *strange(pair[1], rva), not_there(pair[1], rva), pair[1].section))  # have one name of
            fold.append((rva, kept.unit, kept.name))                                                                    # the runtime's
            choices[rva] = kept, [entry for _, entry in at[rva]]
    apart = {rva for equal in like.values() if len(there := {places[key] for key in equal if key in places}) > 1 for rva in there}
    checksum = [(rva, entry.unit, entry.name) for rva in wrong if rva in apart or len({entry.own for _, entry in at[rva]}) > 1
                for _, entry in at[rva]]
    return *([(f"{rva:#x}", unit, name) for rva, unit, name in sorted(rows)] for rows in (fold, checksum)), choices


def needed(rows: list[tuple], choices: dict[int, tuple[Entry, list[Entry]]]) -> list[tuple]:
    """The rows that the stock LINK does not make true by itself, for the objects as they stand in the folder. `chosen` gives LINK's
    sorted list, and of the copies that are equal the first one of it stays. A row is left out if that one is the row's own copy, or
    one of the same object with nothing but other copies of it between the two: then the same bytes come to stand at the same
    address. A row whose copies the list does not have stays."""
    places = chosen.places(FOLDER)
    numbers: dict[str, dict[str, int]] = {}
    functions = defaultdict(list)               # the object -> the sections of all its functions
    for module, number in places:
        functions[module].append(number)

    def section(entry: Entry) -> int | None:
        """Where the function stands in the folder's copy of its object, whose sections may be in another order."""
        if "/" in entry.unit:
            return entry.section
        if entry.unit not in numbers:
            numbers[entry.unit] = {other.name: other.section for other in
                                   reversed(entries(entry.unit, coff.Coff.read(FOLDER / f"base/{entry.unit}.obj")))}
        return numbers[entry.unit].get(entry.name)

    stay = []
    for row in rows:
        kept, equal = choices[int(row[0], 16)]
        listed = [(places[entry.unit, number], entry) for entry in equal
                  if (number := section(entry)) is not None and (entry.unit, number) in places]
        first = min(listed, key=itemgetter(0))[1] if listed else None
        if first is not None and first is not kept and first.unit == kept.unit:
            low, high = sorted((section(first), section(kept)))
            copies = {section(entry) for entry in equal if entry.unit == kept.unit}
            first = kept if all(number in copies for number in functions[kept.unit] if low < number < high) else first
        if first is not kept:
            stay.append(row)
    return stay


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
            if kind == merged.ASSOCIATIVE:
                owner[symbol.section] = number
    return [(number, section.name, model.plain(names.get(number, "-"))) for number, section in enumerate(object_.sections, 1)
            if number not in owner], owner


def blocks(names: list[str]) -> list[int]:
    """Of the adjustors of an object, in its order: the number of the block that each belongs to. The compiler writes the adjustors of a
    class as one block that begins with its deleting destructors."""
    found, number, owner = [], 0, None
    for name in names:
        if name.startswith(("??_E", "??_G")):
            class_ = name[4:THUNK.search(name).start()]
            if class_ != owner:
                number, owner = number + 1, class_
        found.append(number)
    return found


def with_merged(equal: list[tuple[int, str]], names: list[str]) -> list[tuple[tuple[int, int], str]]:
    """The functions of an object that have a place in the original, and with them the adjustors that have none because LINK merged them
    with an equal one: such a one stays inside the block of its class, behind the adjustor in front of it (in front of the first one, if
    the block begins with it), and only whole blocks move. `names`: every function of the object in its order. The key of each is its
    place and how far from it it stands."""
    place = {name: there for there, name in equal}
    thunks = [name for name in names if THUNK.search(name)]
    block = dict(zip(thunks, blocks(thunks)))
    first: dict[int, int] = {}                          # the first place in each block
    for name in thunks:
        if name in place:
            first.setdefault(block[name], place[name])
    found, last, ahead = [], {}, Counter(block[name] for name in thunks)
    for name in names:
        if name in place:
            key = (place[name], 0)
        elif name in block and block[name] in last:
            key = (last[block[name]][0], last[block[name]][1] + 1)
        elif name in block and block[name] in first:
            key = (first[block[name]], -ahead[block[name]])     # in front of the first of its block that has a place
        else:
            continue                                    # nothing of its block has a place: it stays where it is
        if name in block:
            ahead[block[name]] -= 1
            if key[1] >= 0:
                last[block[name]] = key
        found.append((key, name))
    return found


def order(fold: list[tuple]) -> tuple[list[tuple[str, ...]], dict[tuple[str, str, str], list[str]]]:
    """The rows of order.tsv, from the last exact link, and for the page the names of each row's block by (unit, section, name). A block
    is a run of sections of one name that stand side by side in the object and in the original, in the same order. The sections
    that make a longest row in order already stay, as few move as possible, and what moves is a row for each block of it. An adjustor
    without a place of its own has 0x0 as rva.
    `fold`: every choice among equal functions, also those that fold.tsv leaves out because the stock LINK makes them by itself: each
    says which copy of a unit stands where, and LINK's map does not."""
    laid, rows, members = Laid(Beside(link_diff.Images(FOLDER))), [], {}
    mine = laid.beside.mine
    where = {key: here for here, names in mine.names.items() for key in names}
    kept = {(unit, name): int(rva, 16) for rva, unit, name in fold}
    for unit in laid.beside.images.units:
        object_ = coff.Coff.read(cc.BASE / f"{unit.unit}.obj")
        found, functions, beside = defaultdict(list), [], defaultdict(dict)
        for number, section, name in parts(object_)[0]:
            beside[section].setdefault(name, len(beside[section]))      # its place among the sections of this name
            if section == ".text":
                functions.append(name)
            here = next((where[key] for key in ((unit.unit, name), ("-", name)) if key in where), None)
            if section == ".text":                      # LINK's map has the unit of a name, not of the copy that it kept
                there = {kept[unit.unit, name]} if (unit.unit, name) in kept else laid.places.get(here, ())
                mine_too = [rva for rva in there if tables.unit_of(rva) == unit.unit]
            else:
                mine_too = [laid.data.moved[here]] if here in laid.data.moved and mine.sections[here][0] == unit.unit else ()
            if len(mine_too) == 1:
                found[section].append((*mine_too, name))
        for section, equal in found.items():
            taken = {there: name for there, name in reversed(equal)}            # LINK drops the other copies, wherever they stand
            taken |= {there: name for there, name in equal if section == ".text" and (unit.unit, name) in kept}
            placed = [(there, name) for there, name in equal if taken[there] == name]
            keyed = with_merged(placed, functions) if section == ".text" else [((there, 0), name) for there, name in placed]
            rank = {key: at for at, key in enumerate(sorted(key for key, _ in keyed))}
            stay = {keyed[index] for index in in_order([rank[key] for key, _ in keyed])}
            blocks_: list[list[tuple]] = []             # of what does not stay
            for pair, last in zip(keyed, [None, *keyed]):
                if pair not in stay:
                    together = last and last not in stay and rank[pair[0]] == rank[last[0]] + 1 and \
                        beside[section][pair[1]] == beside[section][last[1]] + 1
                    blocks_[-1].append(pair) if together else blocks_.append([pair])
            wanted, was = sorted(keyed), dict(zip(keyed, [((0, 0), "-"), *keyed]))
            before = dict(zip(wanted, [((0, 0), "-"), *wanted]))
            for block in sorted(blocks_):
                (place, apart), name = block[0]
                rows.append((f"{0 if apart else place:#x}", unit.unit, section, name, block[-1][1] if len(block) > 1 else "",
                             before[block[0]][1], was[block[0]][1]))
                members[unit.unit, section, name] = [other for _, other in block]
    return sorted(rows, key=itemgetter(1)), members             # by unit; inside a unit the rows keep their order


class Doubts:
    """What the tables say and the objects do not bear out: shown behind the link, since every change of a source can bring one."""

    def __init__(self):
        self.lines: list[str] = []
        self.units: Counter[str] = Counter()

    def add(self, what: str, table: Path, unit: str, name: str) -> None:
        self.units[unit] += 1
        self.lines.append(f"{what}: {table.name} {unit} {name}")

    def show(self) -> None:
        for line in self.lines[:SHOWN]:
            print(f"[exact] {line}")
        if self.lines:
            print(f"[exact] {len(self.lines)} decisions are in doubt, " + ", ".join(f"{unit} {n}" for unit, n in self.units.most_common(20))
                  + f"{' ...' if len(self.units) > 20 else ''}; `homm4 link --exact --write` renews the tables")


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


def marked(unit: str, data: bytes, attributes: dict[str, int], doubts: Doubts) -> bytes:
    """An object with the original's attributes in these ??_R3: a byte of its data, where the others change numbers of its tables."""
    out, object_ = bytearray(data), coff.Coff.parse(data, unit)
    start = 20 + struct.unpack_from("<H", data, 16)[0]
    found = {symbol.name: symbol for symbol in object_.symbols if symbol.section > 0 and symbol.name in attributes}
    for name in sorted(attributes.keys() - found.keys()):
        doubts.add("stale, not in the object", MARKS, unit, name)
    for name, symbol in found.items():
        raw = struct.unpack_from("<I", data, start + 40 * (symbol.section - 1) + 20)[0]
        struct.pack_into("<I", out, raw + symbol.value + marks.ATTRIBUTES, attributes[name])
    return bytes(out)


def told(unit: str, data: bytes, kept: set[str], merged_: dict[str, int], doubts: Doubts) -> bytes:
    """An object with the decisions about its functions in its tables: MARK as the number of lines, and the checksums."""
    out, object_ = bytearray(data), coff.Coff.parse(data, unit)
    numbers = {entry.name: entry.section for entry in reversed(entries(unit, object_))}
    for table, names in ((FOLD, kept), (CHECKSUMS, set(merged_))):
        for name in sorted(names - numbers.keys()):
            doubts.add("stale, not in the object", table, unit, name)
    start = 20 + struct.unpack_from("<H", data, 16)[0]
    for name in kept & numbers.keys():
        header = start + 40 * (numbers[name] - 1)
        struct.pack_into("<I", out, header + LINES_AT, 0)
        struct.pack_into("<H", out, header + LINES, MARK)
    table, at = struct.unpack_from("<I", data, 8)[0], 0
    records = {numbers[name]: checksum for name, checksum in merged_.items() if name in numbers}
    for symbol in object_.symbols:
        if symbol.name == ".text" and symbol.aux and symbol.section in records:
            struct.pack_into("<I", out, table + 18 * (at + 1) + CHECKSUM, records[symbol.section])
        at += 1 + len(symbol.aux) // 18
    return bytes(out)


def came_true(doubts: Doubts) -> None:
    """Hold the image against the decisions: each function and table stands where the original has it. A choice among equal functions that
    is no longer needed does not show here, since LINK's map does not have the static functions that it merged; `needed` leaves it out
    when the table is made."""
    where = {(symbol.object if symbol.static else "-", model.plain(symbol.name)): symbol.rva for symbol in link_diff.Images(FOLDER).symbols}
    for table in (FOLD, CHECKSUMS, ORDER):
        for row in tsv.read(table):
            if not int(row["rva"], 16):                 # an adjustor that LINK merged: it has no place of its own
                continue
            rva = where.get((row["unit"].rpartition("/")[2], row["name"]), where.get(("-", row["name"])))
            if rva is not None and rva != int(row["rva"], 16):
                doubts.add(f"stands at {rva:#x} and not at {row['rva']}", table, row["unit"], row["name"])


def prepare(kinds: tuple[str, ...], doubts: Doubts) -> None:
    """The folder that LINK runs in: links to what the last `homm4 link` read, and the copies in which a decision is written."""
    given = FOLDER.parent
    if not (given / "heroes4.rsp").is_file():
        raise SystemExit("[exact] run `homm4 link` first: this link reads the same files")
    shutil.rmtree(FOLDER, ignore_errors=True)
    (FOLDER / "base").mkdir(parents=True)
    for path in given.iterdir():
        if path.suffix in (".obj", ".lib", ".res"):
            (FOLDER / path.name).symlink_to(path)
    (FOLDER / model.OUTPUT.name).symlink_to(model.OUTPUT)
    kept, merged_ = defaultdict(set), defaultdict(dict)
    for row in tsv.read(FOLD) if "fold" in kinds else ():
        kept[row["unit"]].add(row["name"])
    for row in tsv.read(CHECKSUMS) if "checksum" in kinds else ():
        merged_[row["unit"]][row["name"]] = int(row["rva"], 16)
    moved = defaultdict(list)
    for row in tsv.read(ORDER):
        if ("text" if row["section"] == ".text" else "data") in kinds:
            moved[row["unit"]].append(row)
    attributes = defaultdict(dict)
    for row in tsv.read(MARKS) if "mark" in kinds and MARKS.is_file() else ():
        attributes[row["unit"]][row["name"]] = int(row["original"])
    lines = []
    for library, path in runtime().items():
        data = bytearray(path.read_bytes())
        for name, body in coff.members(path):
            if names := kept.get(f"{library}/{name.removesuffix('.obj')}"):
                at = data.index(body)
                data[at:at + len(body)] = told(name, body, names, {}, doubts)
        (FOLDER / path.name).write_bytes(data)
    for line in (given / "heroes4.rsp").read_text().splitlines():
        if line.startswith("..\\"):
            unit = Path(line.replace("\\", "/")).stem
            source, copy, line = cc.BASE / f"{unit}.obj", FOLDER / f"base/{unit}.obj", f"base\\{unit}.obj"
            if unit in kept or unit in merged_ or unit in moved or unit in attributes:
                data = source.read_bytes()
                data = marked(unit, data, attributes[unit], doubts) if unit in attributes else data
                data = reorder(unit, data, moved[unit], doubts) if unit in moved else data
                copy.write_bytes(told(unit, data, kept[unit], merged_[unit], doubts))
            else:
                copy.symlink_to(source)
        lines.append(line)
    (FOLDER / "heroes4.rsp").write_text("\n".join(lines) + "\n")
    print(f"[exact] fold: {sum(map(len, kept.values())):,} functions where LINK would keep another copy, the original's goes first; "
          f"checksum: {sum(map(len, merged_.values()))}; order: {sum(map(len, moved.values())):,} blocks of sections; "
          f"mark: {sum(map(len, attributes.values()))} descriptors")


def link() -> tuple[int, str]:
    """Start the copy of LINK, as homm4.build.link starts LINK."""
    tree, image = toolchain(SPEC["toolchain"]["default"]) / "bin", FOLDER / "heroes4.exe"
    for name in PARTS:
        shutil.copyfile(find_ci(tree, name), FOLDER / name)
    (FOLDER / "link.exe").write_bytes(linker())
    return wine.run([str(FOLDER / "link.exe"), "@heroes4.rsp"], cwd=FOLDER, outputs=[image], clock=Pe(VIEW).stamp, limit=LIMIT,
                    native=True, LIB=wine.windows(FOLDER) + ";" + vendor.folders())


def run(names: str, write: bool) -> int:
    kinds = tuple(filter(None, names.split(","))) or KINDS
    if strangers := set(kinds) - set(KINDS):
        raise SystemExit(f"[exact] no kind {' '.join(sorted(strangers))}; there are {' '.join(KINDS)}")
    if write and set(kinds) != set(KINDS):
        raise SystemExit("[exact] --write needs all kinds: the order comes from an image that has every function where the original has it")
    if write:
        if bare := [unit for unit in sources() if (cc.BASE / f"{unit}.obj").is_file() and not (CLAIMS / f"{unit}.tsv").is_file()]:
            raise SystemExit(f"[exact] --write needs the name of every function of the original, and {len(bare)} units have an object "
                             f"and no claims ({' '.join(bare[:5])}{' ...' if len(bare) > 5 else ''}): `homm4 claims UNIT` makes "
                             "them, `homm4 model` the names")
        with timed("choices and checksums"):
            fold, checksums, choices = decide()
            for path, rows, head in zip((FOLD, CHECKSUMS), (fold, checksums), (FOLD_HEAD, CHECKSUM_HEAD)):
                tsv.write(path, ["rva", "unit", "name"], rows, head)
        if marks.MARKS.is_file():
            tsv.write(MARKS, ["rva", "unit", "name", "ours", "original"], marks.differing(), MARK_HEAD)
    if old := stale():
        print(f"[exact] {len(old)} objects are older than their sources")
    for again in (False, True) if write else (False,):          # a second link only if the first one shows another order than the table
        doubts = Doubts()
        prepare(kinds, doubts)
        if write:                                               # the order of the folder's objects decides which rows it takes
            with timed("the choices that the stock LINK gets wrong"):
                tsv.write(FOLD, ["rva", "unit", "name"], needed(fold, choices), FOLD_HEAD)
            doubts = Doubts()
            prepare(kinds, doubts)
        name_source(FOLDER, old)
        with timed("LINK"):
            code, said = link()
        if code or again or not write:
            break
        with timed("order"):
            rows, members = order(fold)
            changed = tsv.write(ORDER, ["rva", "unit", "section", "name", "last", "behind", "was"], rows, ORDER_HEAD)
            exact_page.write([row | {"names": members[row["unit"], row["section"], row["name"]]} for row in tsv.read(ORDER)],
                             list(tsv.read(MARKS)) if MARKS.is_file() else [])
            if not changed:
                break
    (FOLDER / "heroes4.log").write_text(said + "\n")
    for line in said.splitlines()[:40]:
        print(f"[exact] {line}")
    if not code:
        if set(kinds) == set(KINDS):
            came_true(doubts)
            if write and not doubts.lines:
                marks.write(link_diff.Images(FOLDER))
                if tsv.write(MARKS, ["rva", "unit", "name", "ours", "original"], marks.differing(), MARK_HEAD):
                    print(f"[exact] {MARKS.relative_to(ROOT)} has changed: link once more, and the marks are the original's")
        doubts.show()
        print(f"[exact] {(FOLDER / 'heroes4.exe').relative_to(ROOT)}; `homm4 link-diff --image {FOLDER.relative_to(ROOT)}` compares it")
    return code
