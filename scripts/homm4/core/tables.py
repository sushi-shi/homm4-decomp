"""homm4.core.tables - the tracked tables, parsed here and nowhere else."""
from __future__ import annotations

from bisect import bisect_right
from dataclasses import dataclass
from fnmatch import fnmatchcase
from functools import cache

from homm4.core import image, tsv
from homm4.core.project import ROOT, sources

RETAIL = ROOT / image.path("config/retail")
FUNCTIONS = RETAIL / "functions.tsv"
RELOCS = RETAIL / "relocs.tsv"
RUNTIME_MAP = RETAIL / "runtime-map.tsv"
LINK_ORDER = RETAIL / "link-order.tsv"
UNIT_NAMES = RETAIL / "unit-names.tsv"
FOLDS = RETAIL / "folds.tsv"
NUMBERS = RETAIL / "numbers.tsv"
BY_HAND = RETAIL / "names.tsv"
SMARTHEAP = RETAIL / "smartheap.tsv"
VENDOR_OBJECTS = RETAIL / "vendor-objects.tsv"
GAPS = RETAIL / "gaps.tsv"
SYMBOLS = ROOT / image.path("config/symbols")
CHANGED = ROOT / "config/reviews/debug_map.tsv"
ABSENT = ROOT / "config/reviews/absent.tsv"


@dataclass(frozen=True, slots=True)
class Function:
    rva: int
    size: int
    code: int           # the instructions; its switch tables fill the rest


@dataclass(frozen=True, slots=True)
class Gap:
    """Data of the executable for which our source has no variable."""
    section: str
    start: int
    end: int
    before: str
    after: str
    read: str
    conclusion: str


@dataclass(frozen=True, slots=True)
class Name:
    rva: int
    tier: str
    kind: str
    unit: str           # the object that holds it in the debug map
    name: str


@dataclass(frozen=True, slots=True)
class Unit:
    unit: str
    start: int
    lib: str
    basis: str


@dataclass(frozen=True, slots=True)
class Shape:
    """A function of the debug build, as far as its linker map tells."""
    unit: str           # for an inline function the first object that holds it
    kind: str
    sizes: range        # what its size can be: the map gives the room, which may end with padding
    name: str
    calls: tuple[int, ...]


@dataclass(frozen=True, slots=True)
class Place:
    """Data with a name in the debug build."""
    unit: str           # the first object that holds it
    section: str
    at: int
    size: int           # up to the next name
    name: str


@dataclass(frozen=True, slots=True)
class Change:
    """What Complete does otherwise than the debug build, for a reason that somebody has read."""
    cause: str          # as `homm4 debug-map` calls it
    unit: str           # this one and the next are patterns
    name: str           # the name of 2002
    reason: str

    def covers(self, cause: str, unit: str, name: str) -> bool:
        return cause == self.cause and fnmatchcase(unit, self.unit) and fnmatchcase(name, self.name)


@cache
def changes() -> list[Change]:
    """The differences with a reason. A function that absent.tsv calls open has none yet."""
    return ([Change(row["cause"], row["unit"], row["name"], row["reason"]) for row in tsv.read(CHANGED)]
            + [Change("missing", row["unit"], row["name"], row["reason"]) for row in tsv.read(ABSENT)
               if row["verdict"] != "open"])


def rows(path) -> list[dict[str, str]]:
    """The rows of a table that somebody keeps by hand or imports. An image other than the game may not have it yet: then it is empty.
    The tables that a census writes are never read this way: without them nothing can be said."""
    return tsv.read(path) if image.IS_GAME or path.is_file() else []


@cache
def functions() -> list[Function]:
    return [Function(int(row["rva"], 16), int(row["size"], 16), int(row["code"], 16)) for row in tsv.read(FUNCTIONS)]


@cache
def numbers() -> set[int]:
    """Fields of .text whose number only looks like an address of the image, a grey 0x808080 where a variable stands at 0x808080:
    kept by hand, each with its reason (`site_rva value why`). The census cannot tell these from an address."""
    return {int(row["site_rva"], 16) for row in tsv.read(NUMBERS)} if NUMBERS.is_file() else set()


@cache
def relocs() -> list[int]:
    """The RVA of each absolute 4-byte field of .text, in order."""
    return [site for row in tsv.read(RELOCS) if (site := int(row["site_rva"], 16)) not in numbers()]


@cache
def names() -> dict[int, Name]:
    """The imported names of functions."""
    return {int(row["rva"], 16): Name(int(row["rva"], 16), row["tier"], row["kind"], row["unit"], row["name"])
            for row in rows(SYMBOLS / "functions.tsv")}


@cache
def data_names() -> dict[int, str]:
    return {int(row["rva"], 16): row["name"] for row in rows(SYMBOLS / "data.tsv")}


@cache
def runtime() -> dict[int, str]:
    return {int(row["rva"], 16): row["name"] for row in tsv.read(RUNTIME_MAP)}


@cache
def folds() -> list[tuple[int, str]]:
    return [(int(row["rva"], 16), row["name"]) for row in rows(FOLDS)]


@cache
def gaps() -> list[Gap]:
    return [Gap(row["section"], int(row["start"], 16), int(row["end"], 16), row["before"], row["after"], row["read"],
                row["conclusion"]) for row in rows(GAPS)]


@cache
def by_hand() -> list[tuple[int, str, str, str]]:
    """(rva, kind, unit of a static or `-`, name)"""
    return [(int(row["rva"], 16), row["kind"], row["unit"], row["name"]) for row in rows(BY_HAND)]


@cache
def smartheap() -> dict[int, str]:
    """The vendor's names of the functions of SmartHeap that the program kept."""
    return {int(row["rva"], 16): row["name"] for row in rows(SMARTHEAP) if "-" not in (row["rva"], row["name"])}


@cache
def library_units(library: str) -> dict[str, int | None]:
    """The units of haw32m (SmartHeap) or mss32 (Miles) in the order in which LINK loaded their objects, and where the code of each
    begins: None if it is all data. Those have no place in link-order.tsv."""
    found: dict[str, int | None] = {}
    for row in rows(VENDOR_OBJECTS):
        if row["library"] == library:
            found.setdefault(row["unit"], None)
            if row["section"] == ".text":
                found[row["unit"]] = int(row["start"], 16)
    return found


def signature(library: str) -> tuple[int, int] | None:
    """Which compiler signed the objects of haw32m or mss32, as @comp.id says it: product and build."""
    signed, = {row["compiler"] for row in rows(VENDOR_OBJECTS) if row["library"] == library}
    return None if signed == "-" else tuple(map(int, signed.split("/")))


def vendor_units() -> dict[str, int | None]:
    """The units of both."""
    return library_units("mss32") | library_units("haw32m")


def game_units() -> list[str]:
    """The units with a source but for those of SmartHeap and Miles, whose objects came to the game's makers finished."""
    return [unit for unit in sources() if unit not in vendor_units()]


def has_code(unit: str) -> bool:
    """False for a unit that is all data: nothing of it is scored, and it has no place in link-order.tsv."""
    return vendor_units().get(unit, 0) is not None


@cache
def debug_units() -> list[tuple[str, str, bool]]:
    """(unit, library, ends with the template statics) of the debug map, in link order."""
    return [(row["unit"], row["lib"], row["template_statics"] == "yes") for row in rows(SYMBOLS / "units.tsv")]


@cache
def shapes() -> list[Shape]:
    """The game's functions of the debug build, in the order of its objects."""
    table, found = rows(SYMBOLS / "shapes.tsv"), []
    for row, after in zip(table, [*table[1:], None]):
        # Ordinary functions of an object follow each other without a gap. Behind the last one, and behind
        # each inline function, the linker filled up to the next multiple of 16.
        last = row["kind"] == "inline" or after is None or after["kind"] == "inline" or after["unit"] != row["unit"]
        room = int(row["size"], 16)
        found.append(Shape(row["unit"], row["kind"], range(room - 15 if last else room, room + 1), row["name"],
                           tuple(int(at, 16) for at in row["calls"].split() if at != "-")))
    return found


@cache
def places() -> list[Place]:
    """The data with a name of the debug build, by address."""
    return [Place(row["unit"], row["section"], int(row["at"], 16), int(row["size"], 16), row["name"])
            for row in rows(SYMBOLS / "places.tsv")]


@cache
def link_order() -> list[Unit]:
    units = [Unit(row["unit"], int(row["start"], 16), row["lib"], row["basis"]) for row in tsv.read(LINK_ORDER)]
    for before, after in zip(units, units[1:]):
        if after.start <= before.start:
            raise SystemExit(f"{LINK_ORDER}: {after.unit} does not start behind {before.unit}")
    return units


@cache
def unit_names() -> dict[int, str]:
    """The start of a unit that no symbol names -> its name."""
    return {int(row["start"], 16): row["unit"] for row in rows(UNIT_NAMES)}


def unit_of(rva: int) -> str:
    """The unit whose interval holds an address of .text."""
    units = link_order()
    at = bisect_right(units, rva, key=lambda unit: unit.start) - 1
    if at < 0:
        raise ValueError(f"{rva:#x} lies in front of the first unit")
    return units[at].unit
