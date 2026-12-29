"""homm4.census.loading - which section of which library object stands where, by the order in which LINK loaded the objects.

LINK lays down the sections of one name object by object, in the order of loading, and inside of an object in the object's own
order. Of the functions in a section of their own it leaves out what nothing needs, what an object in front has under the same name,
and what is equal to another one:

    loaded     wincore.obj | A | b | C |   ctl3d.obj | D |   appmodul.obj | e | F |
    image      | A | C |..| D |..| e | F |

So with the order of loading the whole stretch can be read from its start to its end, and no function in it stays without a name,
however short it is or however many others have its bytes. That the reading comes out at the end proves the order.

library-order.tsv holds the order: it is that of our own link, whose imports and objects by compiler are the original's, too.
`homm4 --image editor link --order` writes it, from the files of the last link.
"""
from __future__ import annotations

from collections.abc import Iterable, Iterator

from homm4.census import libraries
from homm4.census.libraries import PADDING, Placed, Section, padding
from homm4.core import tables, tsv
from homm4.core.pe import Pe

TABLE = tables.RETAIL / "library-order.tsv"
ZONES = tables.RETAIL / "library-zones.tsv"
#: How the place of a function was found, beside the three ways of libraries.py.
ORDER = "order"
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


def read(image: Pe, sections: list[Section], start: int, stop: int, others: dict[int, int]) -> list[Placed]:
    """The sections in [start, stop), or nothing if no choice of them fills it. `others`: stretches of other libraries, start -> end."""
    data = image.read(start, stop - start)

    def steps(first: int, at: int) -> Iterator[tuple[int, int]]:
        """(section, its place) for each that can stand next, behind `at`."""
        align = 1                               # an empty section leaves nothing but its alignment
        for index in range(first, len(sections)):
            section = sections[index]
            place = at + -(start + at) % max(align, section.section.align)
            if not section.section.size:
                align = max(align, section.section.align)
            elif section.fits(data, place) and padding(data, at, place):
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
    return overlay(found, read(image, sections(), own[0][0], own[-1][1], others), own)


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
