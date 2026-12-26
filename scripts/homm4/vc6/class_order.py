"""homm4.vc6.class_order - what the original says of the order of the classes in the compiler's memory, unit by unit.

    an image of `homm4 link` --laid beside the original--> build/order/places.tsv       where the original has what LINK took of a unit
                                                           build/order/checksums.tsv    adjustors that LINK merged there and not in ours

Each class has a key, bits 2 to 13 of the address of its record (homm4.vc6.memory). In the object of a unit

    type information    what one function needs is written with the highest key first
    adjustors           a block for each class with virtual functions, the lowest key first. The deleting destructors name their class;
                        another adjustor stands in the block of the first class that needs it (config/vc6/adjustor-blocks.tsv)
    the mark            of the classes that have t_uncopyable twice among their bases, through a cache, the lowest one is called
                        ambiguous in its ??_R3. If none is, the lowest one is not written by the unit

so the places in the original give conditions between the keys of two classes. A record is known by the name of its class alone, without
a namespace: a condition with a name that two classes of a unit have is left out and counted.
"""
from __future__ import annotations

import hashlib
import re
from collections import Counter, defaultdict
from collections.abc import Iterable, Iterator
from dataclasses import dataclass, field, replace
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build import merged
from homm4.build.beside import Beside
from homm4.build.laid import Laid
from homm4.build.link_diff import IMAGE, Images
from homm4.compare.order import THUNK
from homm4.core import coff, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources
from homm4.vc6.memory import Condition, Order, Requests, key

OUT, BLOCKS = ROOT / "build/order", ROOT / "config/vc6/adjustor-blocks.tsv"
AMBIGUOUS = 4                           # in the attributes of ??_R3, its second dword
#: t_abstract_cache_data has t_uncopyable once, and so do these that derive from it alone.
NOT_TWICE = {"t_abstract_cache_data", "t_adjusted_bitmap_cache_data", "t_adjusted_animation_cache_data", "t_bitmap_layer_cache_data"}
TEMPLATE = "$DBAB@"                     # in the name of the template itself, which has a record like its instances
TYPE, ADJUSTORS, MARK, CHECKSUM, OTHER, CODE = "type information", "adjustors", "mark", "checksum", "other", "code"


# ---------------------------------------------------------------- the original
def own_checksums(images: Images) -> Iterator[tuple[str, str]]:
    """(unit, adjustor) of those that LINK merged with an equal one in the original and not in ours, because in ours the name of a
    function went into the checksum: another adjustor to it stands in front there."""
    there, here, names = defaultdict(set), defaultdict(set), defaultdict(list)
    for original, ours in merged.slots(images):
        there[original].add(ours)
        here[ours].add(original)
    for symbol in images.symbols:
        if symbol.function:
            names[symbol.rva].append(symbol)
    for original, several in there.items():
        for symbol in (symbol for ours in several if len(several) > 1 for symbol in names[ours]):
            for unit in merged.owners(images.objects, symbol.object, symbol.name):
                alone = any(tables.unit_of(other) == unit for other in here[symbol.rva] - {original})
                if not alone and merged.checksum_of(images.objects, unit, symbol.name) != "its bytes":
                    yield unit, symbol.name


def write_places(folder: Path) -> None:
    """Both tables, from the image in the folder. Left out is what says nothing of a unit's order: a thing that stands alone between those of
    other units, and a function that LINK merged with others, since it may be the copy of any of them."""
    files = [folder / name for name in (IMAGE, Path(IMAGE).with_suffix(".map").name)]
    record = OUT / "places.key"
    now = "".join(f"{hashlib.sha256(path.read_bytes()).hexdigest()}\n" for path in (*files, Path(__file__)))
    if record.is_file() and record.read_text() == now:
        return
    print(f"[order] reading {folder}", flush=True)
    images = Images(folder)
    laid = Laid(Beside(images))
    found = {(laid.data.where(laid.theirs, rva), rva, unit, name) for rva, unit, name in laid.names()
             if unit in sources() and not name.startswith(".")}         # .bf and .lf are marks for a debugger
    units: dict[str, dict[int, set[str]]] = defaultdict(lambda: defaultdict(set))
    functions = defaultdict(set)
    for section, rva, unit, name in found:
        units[section][rva].add(unit)
        if section == ".text" and not THUNK.search(name):
            functions[rva].add(re.sub(r"^\?\?_E", "??_G", name))       # two names of one function
    kept = []
    for section, at in units.items():
        addresses = sorted(at)
        beside = {rva: at.get(before, set()) | at.get(after, set())
                  for before, rva, after in zip([-1, *addresses], addresses, [*addresses[1:], -1])}
        kept += [(unit, f"{rva:#x}", name) for where, rva, unit, name in found if where == section and unit in beside[rva]
                 and (len(functions[rva]) < 2 or THUNK.search(name))]
    banner = f"Made by `homm4 order --states` from {folder}: "
    tsv.write(OUT / "places.tsv", ["unit", "rva", "name"], sorted(kept), banner + "where the original has what LINK took of each unit.")
    tsv.write(OUT / "checksums.tsv", ["unit", "name"], sorted(set(own_checksums(images))),
              banner + "adjustors that the original has with a checksum of their bytes alone.")
    record.write_text(now)


@dataclass
class Original:
    """What the original says of one unit."""
    places: dict[str, int] = field(default_factory=dict)            # decorated name -> RVA
    marks: dict[str, bool] = field(default_factory=dict)            # ??_R3 of a class -> whether it is called ambiguous
    checksums: list[str] = field(default_factory=list)

    @property
    def speaks(self) -> bool:
        """Whether it says anything of the order of the classes."""
        types = sum(name.startswith("??_R4") for name in self.places)
        return types > 1 or sum(bool(THUNK.search(name)) for name in self.places) > 1 or any(map(is_twice, map(scope, self.marks)))


@cache
def originals() -> dict[str, Original]:
    image, found = Pe(VIEW), defaultdict(Original)
    for row in tsv.read(OUT / "places.tsv"):
        one, rva = found[row["unit"]], int(row["rva"], 16)
        one.places[row["name"]] = rva
        if row["name"].startswith("??_R3"):
            one.marks[row["name"]] = bool(image.dword(rva + 4) & AMBIGUOUS)
    for row in tsv.read(OUT / "checksums.tsv"):
        found[row["unit"]].checksums.append(row["name"])
    return dict(found)


# ---------------------------------------------------------------- an object
class Piece(NamedTuple):
    """A section of an object, by the first name in it."""
    name: str
    section: coff.Section


def pieces(object_: coff.Coff) -> list[Piece]:
    first: dict[int, str] = {}
    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.storage in (coff.EXTERNAL, coff.STATIC) and not symbol.name.startswith("."):
            first.setdefault(symbol.section, model.plain(symbol.name))
    return [Piece(first.get(number, "-"), section) for number, section in enumerate(object_.sections, 1)]


def in_text(piece: Piece) -> bool:
    return piece.section.name.startswith(".text")


def scope(name: str) -> str:
    """The class that a name belongs to and what follows it: ??_R4x@@6B@ and ??_Ex@@W7AEPAXI@Z begin with it, ?f@x@@W7AEXXZ has it second."""
    if name.startswith("??_"):
        return name[5 if name[3] == "R" else 4:]
    return name[name.index("@", 1) + 1:] if "@" in name[1:] else ""


def is_twice(name: str) -> bool:
    """Whether a class has t_uncopyable twice among its bases, by its name: t_abstract_resource_cache_data and what derives from it."""
    head = name.split("@")[0].removeprefix("?$")
    return head.endswith("cache_data") and head not in NOT_TWICE and TEMPLATE not in name


def is_marked(piece: Piece) -> bool:
    return bool(piece.section.data[4] & AMBIGUOUS)


# ---------------------------------------------------------------- the conditions
class Names:
    """The classes of a unit and of its precompiled header by name."""

    def __init__(self, requests: Requests, header: Requests | None):
        self.tables = []
        for one, inside in ((requests, True), (header, False)):
            found = defaultdict(list)
            for number, class_ in enumerate(one.classes if one else ()):
                found[class_.name].append(number if inside else -1 - key(class_.address))
            self.tables.append((found, [name for name in found if name.startswith("?$")]))

    def number(self, name: str) -> int | None:
        """The class that a decorated name begins with, as in Condition. None: there is no class of the name, or there are several."""
        for found, templates in self.tables:
            if name.startswith("?$"):
                leaf = max((one for one in templates if name.startswith(one + "@")), key=len, default=None)
            else:
                leaf = name.split("@")[0]
            if leaf in found:
                return found[leaf][0] if len(found[leaf]) == 1 else None
        return None


@dataclass(frozen=True)
class Demand:
    """What the classes of a unit have to fulfil, and between which names each condition stands."""
    order: Order
    reasons: tuple[tuple[str, str, str], ...] = ()          # of each condition: what shows it, the lower class, the higher one
    lost: int = 0                                           # conditions that no class could be found for


def chain(kind: str, found: Iterable[str], names: Names) -> Demand:
    """These things stand in this order, so their classes have rising keys."""
    row, lost = [], 0
    for name in found:
        number = names.number(scope(name))
        if number is None:
            lost += 1
        elif number not in [known for known, _ in row]:
            row.append((number, name))
    pairs = [(a, b) for a, b in zip(row, row[1:]) if a[0] >= 0 or b[0] >= 0]
    return Demand(Order(tuple(Condition(a[0], b[0]) for a, b in pairs)), tuple((kind, a[1], b[1]) for a, b in pairs), lost)


def together(demands: Iterable[Demand]) -> Demand:
    demands = list(demands)
    return Demand(Order(tuple(condition for one in demands for condition in one.order.conditions)),
                  tuple(reason for one in demands for reason in one.reasons), sum(one.lost for one in demands))


def flushes(found: list[Piece]) -> list[list[str]]:
    """The type information that stands together, between two functions."""
    groups: list[list[str]] = [[]]
    for piece in found:
        if in_text(piece):
            groups.append([])
        elif piece.name.startswith("??_R4"):
            groups[-1].append(piece.name)
    return [group for group in groups if group]


def destructors(found: list[Piece]) -> list[str]:
    """The adjustors that name their own class."""
    return [piece.name for piece in found if in_text(piece) and piece.name.startswith("??_E") and THUNK.search(piece.name)]


@cache
def blocks() -> dict[str, list[tuple[str, str]]]:
    found = defaultdict(list)
    for row in tsv.read(BLOCKS):
        found[row["unit"]].append((row["block"], row["behind"]))
    return dict(found)


def demand(unit: str, original: Original, found: list[Piece], requests: Requests, names: Names) -> Demand:
    """What the original says."""
    there = original.places
    shared = {rva for rva, count in Counter(there[piece.name] for piece in found if in_text(piece) and piece.name in there).items() if count > 1}
    parts = [chain(TYPE, sorted((name for name in group if name in there), key=there.get, reverse=True), names) for group in flushes(found)]
    parts.append(chain(ADJUSTORS, sorted((name for name in destructors(found) if name in there and there[name] not in shared), key=there.get), names))
    for lower, higher in blocks().get(unit, ()):
        parts.append(chain(ADJUSTORS, (f"??_E{lower}", f"??_E{higher}"), names))
    twice = [number for number, class_ in enumerate(requests.classes) if is_twice(class_.name)]
    written = {number: marked for name, marked in original.marks.items()
               if (number := names.number(scope(name))) is not None and number in twice}
    marked = next((number for number, is_ambiguous in written.items() if is_ambiguous), None)
    if marked is not None:
        others = [number for number in twice if number != marked]
        parts.append(Demand(Order(tuple(Condition(marked, other) for other in others)),
                            tuple((MARK, requests.classes[marked].name, requests.classes[other].name) for other in others)))
    result = together(parts)
    if written and marked is None:
        order = replace(result.order, written=tuple(written), unwritten=tuple(number for number in twice if number not in written))
        return replace(result, order=order)
    return result


def law(found: list[Piece], names: Names) -> Demand:
    """The same for our own object, in the order in which it stands there. The calculated keys have to fulfil it."""
    return together([*(chain(TYPE, reversed(group), names) for group in flushes(found)), chain(ADJUSTORS, destructors(found), names)])


# ---------------------------------------------------------------- the last word: the object itself
def shapes(found: list[Piece]) -> Counter:
    """Every function with its code and what it refers to."""
    def name(text: str) -> str:
        return re.sub(r"^(_?\$[A-Z]+)\d+$", r"\1", model.plain(text))       # what the compiler numbers
    return Counter((name(piece.name), bytes(piece.section.data), tuple((one.offset, one.kind, name(one.symbol.name)) for one in piece.section.relocations))
                   for piece in found if piece.section.code)


class Fault(NamedTuple):
    kind: str
    first: str
    second: str = ""                    # what stands behind it in ours and in front of it in the original


def faults(path: Path, original: Original) -> list[Fault]:
    """What stands in another order in this object than in the original, and what LINK or a debugger sees of it."""
    ours, found = pieces(coff.Coff.read(path)), []
    for section in (".text", ".rdata", ".data"):
        row = [(piece, original.places[piece.name]) for piece in ours if piece.name in original.places
               and piece.section.name.split("$")[0] == section and "$x" not in piece.section.name]
        count = Counter(rva for _, rva in row)
        row = [(piece, rva) for piece, rva in row if count[rva] == 1]       # LINK merged the others
        for (a, before), (b, behind) in zip(row, row[1:]):
            if a.section.name == b.section.name and before > behind:
                kind = (TYPE if a.name.startswith("??_R") or b.name.startswith("??_R")
                        else ADJUSTORS if THUNK.search(a.name) and THUNK.search(b.name) else OTHER)
                found.append(Fault(kind, a.name, b.name))
    merged.comdats.cache_clear()
    there = {one.name for one in merged.comdats(path.parent, path.stem)}
    found += [Fault(CHECKSUM, name) for name in original.checksums
              if name in there and merged.checksum_of(path.parent, path.stem, name) != "its bytes"]
    return found + [Fault(MARK, piece.name) for piece in ours if piece.name in original.marks and is_marked(piece) != original.marks[piece.name]]
