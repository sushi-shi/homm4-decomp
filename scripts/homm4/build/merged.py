"""Functions that are one in the original and two in our link, or the other way round, and what their checksums say.

The slots of the virtual tables pair the two images: a table has the same slots in both, so what stands in a slot of ours is what
stands in that slot of the original. This also reaches the adjustors, which have no name of their own in the executable.

    slot   original    ours
     3     0x404b70    0x404b40  f        one place there, two here: LINK made f and g one in the original, and not in ours
     9     0x404b70    0x7dc5c0  g

LINK merges two functions only if the checksums are equal that the compiler wrote into their COMDAT records. The checksum is a CRC
of the bytes and of each long name that enters the string table while the function's section is still the current one. Behind an
adjustor that is the target of the next adjustor, unless the object has mentioned it before (docs/matching/README.md, "What the
choice among equal functions says").
"""

from __future__ import annotations

import struct
import zlib
from collections import defaultdict
from functools import cache
from pathlib import Path
from typing import TYPE_CHECKING, Iterator, NamedTuple

from homm4.core import coff, tsv
from homm4.core.exact_link import ASSOCIATIVE

if TYPE_CHECKING:
    from homm4.build.link_diff import Images

CHECKSUM, SELECTION = 8, 14             # in the auxiliary record of a section symbol
SHOWN = 4                               # functions of one place


class Comdat(NamedTuple):
    name: str
    data: bytes
    checksum: int
    target: str | None                  # what its last relocation refers to


def crc(data: bytes) -> int:
    """The compiler's checksum: CRC-32 that starts with 0 and is not inverted at the end."""
    return zlib.crc32(data, 0xFFFFFFFF) ^ 0xFFFFFFFF


@cache
def comdats(objects: Path, unit: str) -> list[Comdat]:
    """The COMDAT functions of an object, in its order, without the exception parts."""
    path = objects / f"{unit}.obj"
    if not path.is_file():
        return []
    parsed = coff.Coff.read(path)
    records: dict[int, tuple[int, int]] = {}
    names: dict[int, str] = {}
    for symbol in parsed.symbols:
        if symbol.section <= 0:
            continue
        if symbol.storage == coff.STATIC and symbol.aux and symbol.section not in records:
            records[symbol.section] = struct.unpack_from("<I", symbol.aux, CHECKSUM)[0], symbol.aux[SELECTION]
        elif symbol.section in records and symbol.storage in (coff.EXTERNAL, coff.STATIC):
            names.setdefault(symbol.section, symbol.name)
    return [Comdat(names[number], bytes(section.data), records[number][0],
                   section.relocations[-1].symbol.name if section.relocations else None)
            for number, section in enumerate(parsed.sections, 1)
            if section.code and section.flags & coff.COMDAT and number in names and records[number][1] != ASSOCIATIVE]


@cache
def owners(objects: Path, unit: str, name: str) -> list[str]:
    """The units that have the function: the map gives a merged one to the object whose copy LINK kept."""
    if any(function.name == name for function in comdats(objects, unit)):
        return [unit]
    text = name.encode()
    return [path.stem for path in sorted(objects.glob("*.obj"))
            if text in path.read_bytes() and any(function.name == name for function in comdats(objects, path.stem))]


def checksum_of(objects: Path, unit: str, name: str) -> str:
    """What went into the checksum of a function."""
    functions = comdats(objects, unit)
    place = next(n for n, function in enumerate(functions) if function.name == name)
    function = functions[place]
    if function.checksum == crc(function.data):
        return "its bytes"
    after = functions[place + 1].target if place + 1 < len(functions) else None
    if after and function.checksum == crc(function.data + after.encode() + b"\0"):
        return f"its bytes and {after}"
    return "its bytes and something else"


def slots(images: Images) -> set[tuple[int, int]]:
    """(RVA in the original, RVA in ours) of the functions in the same slot of the same table."""
    rows = [(row["name"], int(row["rva"], 16)) for row in tsv.read(images.named)]
    tables = {name: rva for name, rva in rows if name.startswith("??_7")}
    ours = {symbol.name: symbol.rva for symbol in images.symbols if symbol.name in tables}
    after = []
    for places in ({rva for _, rva in rows}, {symbol.rva for symbol in images.symbols}):
        ordered = sorted(places)
        after.append(dict(zip(ordered, ordered[1:])))
    found = set()
    for name, here in ours.items():
        there = tables[name]
        for offset in range(0, min(after[0].get(there, there) - there, after[1].get(here, here) - here), 4):
            slot = images.theirs.dword(there + offset) - images.theirs.base, images.ours.dword(here + offset) - images.ours.base
            if not (images.theirs.in_text(slot[0]) and images.ours.in_text(slot[1])):
                break
            found.add(slot)
    return found


def lines(images: Images) -> Iterator[str]:
    names = defaultdict(list)
    for symbol in images.symbols:
        if symbol.function:
            names[symbol.rva].append(symbol)

    def functions(rva: int) -> Iterator[str]:
        same = names[rva]
        yield f"    ours {rva + images.ours.base:#x}" + (f", {len(same)} functions" if len(same) > 1 else "")
        for symbol in same[:SHOWN]:
            for unit in owners(images.objects, symbol.object, symbol.name):
                yield f"      {unit}: {symbol.name}\n        checksum of {checksum_of(images.objects, unit, symbol.name)}"

    pairs = slots(images)
    there, here = defaultdict(set), defaultdict(set)
    for original, ours in pairs:
        there[original].add(ours)
        here[ours].add(original)
    apart = {rva: sorted(others) for rva, others in sorted(there.items()) if len(others) > 1}
    yield (f"[link-diff] the virtual tables name {len(there):,} functions of the original and {len(here):,} of ours; "
           f"{len(apart)} are one there and several here")
    for rva, others in apart.items():
        yield f"  original {rva + images.theirs.base:#x}"
        for ours in others:
            yield from functions(ours)
    one = {rva: sorted(others) for rva, others in sorted(here.items()) if len(others) > 1}
    yield f"[link-diff] {len(one)} are one here and several there"
    for rva, others in one.items():
        yield "  original " + " and ".join(f"{original + images.theirs.base:#x}" for original in others)
        yield from functions(rva)
