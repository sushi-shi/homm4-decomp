"""homm4.census.loading - which section of which library object stands where, by the order in which LINK loaded the objects.

LINK lays down the sections of one name object by object, in the order of loading, and inside of an object in the object's own
order. Of the functions in a section of their own it leaves out what nothing needs, what an object in front has under the same name,
and what is equal to another one:

    loaded     wincore.obj | A | b | C |   ctl3d.obj | D |   appmodul.obj | e | F |
    image      | A | C |..| D |..| e | F |

So with the order of loading the whole stretch can be read from its start to its end, and no function in it stays without a name,
however short it is or however many others have its bytes. That the reading comes out at the end proves the order.

Of several equal functions side by side the bytes do not say which ones were left out. The program does: a function whose bytes are
its own calls the others, and a virtual table that such a one names has their addresses (`leads`). A function stands only where its name leads.

library-order.tsv holds the order: it is that of our own link, whose imports and objects by compiler are the original's, too.
`homm4 --image editor link --order` writes it, from the files of the last link.
"""
from __future__ import annotations

import struct
from collections import defaultdict
from collections.abc import Iterable, Iterator
from functools import cache

from homm4.census import libraries
from homm4.census.libraries import PADDING, Placed, Section, padding
from homm4.core import coff, tables, tsv
from homm4.core.pe import Pe
from homm4.core.project import toolchain

TABLE = tables.RETAIL / "library-order.tsv"
ZONES = tables.RETAIL / "library-zones.tsv"
#: How the place of a function was found, beside the three ways of libraries.py.
ORDER = "order"
PUBLIC = (coff.EXTERNAL, coff.WEAK)              # the symbols that mean the same in every object
NOWHERE = 0                                     # the place of a function that LINK left out
#: The names in library-zones.tsv of the libraries that the program's row in config/project.toml names.
READ = ("nafxcw", "libcmt", "libcpmt", "ctl3d")


def sections() -> list[Section]:
    """All code sections of the loaded objects in the order in which LINK lays them down: those named .text, then the others by name."""
    order, elsewhere = {}, {}
    for at, row in enumerate(tsv.read(TABLE)):
        order[row["library"], row["member"]], elsewhere[row["library"], row["member"]] = at, set(row["elsewhere"].split(" "))
    found = [section for section in libraries.sections(empty=True) if (key := (section.library, section.member)) in order
             and not (section.section.once and section.parts and section.parts[0][2] in elsewhere[key])]
    return sorted(found, key=lambda s: (s.section.name != ".text", s.section.name, order[s.library, s.member], s.order))


@cache
def loaded() -> dict[tuple[str, str], coff.Coff]:
    """(library, object) -> the object, in the order of loading."""
    order = {(row["library"], row["member"]): None for row in tsv.read(TABLE)}
    read = {key: coff.Coff.parse(body, member) for compiler, path in libraries.archives()
            for member, body in coff.members(toolchain(compiler) / path) if (key := (path.rpartition("/")[2], member)) in order}
    return {key: read[key] for key in order}


def references(image: Pe, section: coff.Section, at: int) -> Iterator[tuple[coff.Symbol, str, int]]:
    """(symbol, the name that LINK looks for, its place) for each reference of a section that stands at `at`."""
    for fixup in section.relocations if section.data else ():
        there = image.dword(at + fixup.offset) - struct.unpack_from("<I", section.data, fixup.offset)[0]
        if fixup.kind in (coff.REL32, coff.DIR32):
            there += at + fixup.offset + 4 if fixup.kind == coff.REL32 else -image.base
            name = fixup.symbol.name            # a deleting destructor for arrays, which nobody has written: LINK takes the usual one
            yield fixup.symbol, name.replace("??_E", "??_G", 1) if fixup.symbol.storage == coff.WEAK else name, there & 0xFFFFFFFF


def holds(image: Pe, section: coff.Section, at: int) -> bool:
    """Whether the program has the bytes of this section at `at`, the fields that LINK fills in left out."""
    if (home := image.section_at(at)) is None or at + section.size > home.rva + home.size:
        return False
    data = image.read(at, section.size)
    return all(data[offset:offset + len(run)] == run for offset, run in libraries.runs(section))


def leads(image: Pe, certain: Iterable[Placed]) -> dict[str, int]:
    """The public names of the libraries that lead to one place of the program. `certain`: functions whose place is known. Their
    references give the places of other names, and those of tables, whose references are followed in the same way."""
    objects = loaded()
    defined: dict[str, tuple[tuple[str, str], int, int]] = {}
    for key, object_ in objects.items():
        for symbol in object_.symbols:
            if symbol.section > 0 and symbol.storage == coff.EXTERNAL:
                defined.setdefault(symbol.name, (key, symbol.section, symbol.value))
    found: dict[str, set[int]] = defaultdict(set)
    base = {(key, place.section.order): place.at for place in certain if (key := (place.section.library, place.section.member)) in objects}
    open_ = list(base)
    while open_:
        key, number = open_.pop()
        for symbol, name, there in references(image, objects[key].sections[number - 1], base[key, number]):
            owner, inner, offset = (key, symbol.section, symbol.value) if symbol.storage not in PUBLIC else defined.get(name, (key, 0, 0))
            section = objects[owner].sections[inner - 1] if inner > 0 else None
            if section and section.data and not section.code and not holds(image, section, there - offset):
                continue                        # the table does not stand there, so the function that says so is another one
            if symbol.storage in PUBLIC:
                found[name].add(there)
            if section and not section.code and (owner, inner) not in base:
                base[owner, inner] = there - offset
                open_.append((owner, inner))
    return {name: places.pop() for name, places in found.items() if len(places) == 1}


def read(image: Pe, sections: list[Section], start: int, stop: int, others: dict[int, int], names: dict[str, int]) -> list[Placed]:
    """The sections in [start, stop), or nothing if no choice of them fills it. `others`: stretches of other libraries, start -> end.
    `names`: what is known to stand at one place only."""
    data = image.read(start, stop - start)

    def agrees(section: Section, at: int) -> bool:
        own = names.get(section.parts[0][2], at) if section.section.once and section.parts else at
        return own == at and all(symbol.storage not in PUBLIC or names.get(name, there) == there
                                 for symbol, name, there in references(image, section.section, at))

    def steps(first: int, at: int) -> Iterator[tuple[int, int]]:
        """(section, its place) for each that can stand next, behind `at`."""
        align = 1                               # an empty section leaves nothing but its alignment
        for index in range(first, len(sections)):
            section = sections[index]
            place = at + -(start + at) % max(align, section.section.align)
            if not section.section.size:
                align = max(align, section.section.align)
            elif section.fits(data, place) and padding(data, at, place) and agrees(section, start + place):
                yield index, place

    def skip(at: int) -> int:
        while (other := next((begin for begin in others if 0 <= begin - start - at <= PADDING), None)) is not None:
            at = others[other] - start
        return at

    at = skip(0)
    path, dead = [(0, at, steps(0, at))], set()
    taken: list[tuple[int, int]] = []
    while path:
        first, at, choices = path[-1]
        if at >= len(data) or padding(data, at, len(data)):
            return [Placed(start + place, sections[index], ORDER) for index, place in taken]
        for index, place in choices:
            after = index + 1, skip(place + sections[index].section.size)
            if after not in dead:
                taken.append((index, place))
                path.append((*after, steps(*after)))
                break
        else:
            dead.add((first, at))
            path.pop()
            if taken:
                taken.pop()
    return []


def placed(image: Pe, low: int, high: int) -> list[Placed]:
    """libraries.placed, with the stretches of the compiler's libraries read by the order of loading, where a table has it."""
    found = libraries.placed(image, low, high)
    if not TABLE.is_file():
        return found
    zones = [(row["lib"], int(row["start"], 16)) for row in tables.rows(ZONES)]
    spans = [(lib, start, stop) for (lib, start), (_, stop) in zip(zones, zones[1:])]
    own = [(start, stop) for lib, start, stop in spans if lib in READ]
    others = {start: stop for lib, start, stop in spans if lib not in READ and own[0][0] < start < own[-1][1]}
    parts = tables.RETAIL / "toolkit-sections.tsv"
    others |= {int(row["start"], 16): int(row["end"], 16) for row in tsv.read(parts) if row["section"].startswith(".text")}
    certain = [place for place in found if place.how == libraries.BYTES and not any(
        start <= place.at < stop for start, stop in others.items())]
    names = leads(image, certain)
    while True:
        better = read(image, sections(), own[0][0], own[-1][1], others, names)
        # Now all of them are followed. One that does not stand where its name leads was read wrongly, and what it names is wrong, too.
        astray = against(better, leads(image, better))
        if not astray:
            return overlay(found, better, own)
        seen = leads(image, [place for place in better if place not in astray.values()])
        names |= {name: seen[name] for name in against(better, seen)} or dict.fromkeys(astray, NOWHERE)


def against(read: Iterable[Placed], names: dict[str, int]) -> dict[str, Placed]:
    """The functions that were read at another place than `names` has for them."""
    return {name: place for place in read if place.section.section.once and place.section.parts
            and names.get(name := place.section.parts[0][2], place.at) != place.at}


def overlay(found: list[Placed], better: list[Placed], own: Iterable[tuple[int, int]]) -> list[Placed]:
    if not better:
        raise SystemExit(f"[loading] {TABLE.name} is not the order of loading: the sections of its objects do not fill the stretch")
    kept = [place for place in found if not any(start <= place.at < stop for start, stop in own)]
    # What the search by bytes found alone says so on, and the toolkit has copies of MFC's functions among MFC's own.
    inside = {place.at: place for place in better}
    for place in found:
        other = inside.get(place.at)
        if other and place.how == libraries.BYTES and (place.section.group, place.section.order) == (other.section.group, other.section.order):
            other.how = libraries.BYTES
    filled = [(place.at, place.at + place.section.section.size) for place in better]
    kept += [place for place in found if place.at not in inside and any(start <= place.at < stop for start, stop in own)
             and not any(start < place.at + place.section.section.size and place.at < stop for start, stop in filled)]
    return sorted([*kept, *better], key=lambda place: place.at)
