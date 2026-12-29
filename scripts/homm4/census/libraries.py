"""homm4.census.libraries - the functions of the C and C++ runtime, found by their bytes.

The runtime stands behind the game's objects. An object of LIBCMT packs all its
functions into one section, so padding does not separate them; but we have the
library itself. A section of a library object is looked for in that part of
.text with its relocated fields masked:

    object   55 8b ec e8 .. .. .. .. 83 c4 04 5d c3
    image    55 8b ec e8 1f 02 00 00 83 c4 04 5d c3

A section gives the start, size and absolute relocations of each of its
functions, and their names when no other section of the libraries has the same
bytes (memcpy and memmove do).

A program with the static MFC (the campaign editor) names NAFXCW.LIB in its row
of config/project.toml. There every function is a section of its own, and many
are too short to be found by their bytes alone. LINK lays the sections of one
object and one name (`.text`, `.text$AFX_CORE1`) down in the order of the
object, so a short one is taken where it stands next to a found one:

    object  wincore.obj     | A | b | C |           b: 6 bytes, 2 of them fixed
    image                 ..| A | b | C |..         A and C found by their bytes, b by its place

What is still open between two found sections is tried against every section of
the libraries, at that very address. `how` says which of the three it was.

Where a table has the order in which LINK loaded the objects, that decides instead: loading.py.
"""
from __future__ import annotations

from collections import defaultdict
from dataclasses import dataclass

from homm4.core import coff, image as images
from homm4.core.pe import Pe
from homm4.core.project import toolchain

LIBRARIES = (("msvc6-sp5", "lib/LIBCMT.LIB"), ("msvc6-sp5", "lib/LIBCPMT.LIB"))
#: The first function of the runtime. In front of it the game's own objects
#: hold copies of the C++ library's templates.
FIRST = "?_JumpToContinuation@@YGXPAXPAUEHRegistrationNode@@@Z"
#: Fewer fixed bytes than this fit too many places.
ENOUGH = 12
#: LINK fills up to the next multiple of 16 at most.
PADDING = 15
#: Between two found sections that are farther apart stands another library: there only the neighbours' objects are tried.
FAR = 0x400
#: How the place of a function was found.
BYTES, PLACE, ALIKE = "bytes", "place", "alike"


@dataclass(frozen=True)
class Function:
    rva: int
    size: int
    name: str                   # empty when two library functions have these bytes
    library: str
    member: str
    fields: tuple[int, ...]     # RVAs of its absolute relocations
    segment: str = ".text"      # the name of its section in the object
    how: str = BYTES


def runs(section: coff.Section) -> list[tuple[int, bytes]]:
    """The stretches of a section between its relocated fields."""
    result, at = [], 0
    for offset in [*sorted(fixup.offset for fixup in section.relocations), section.size]:
        if offset > at:
            result.append((at, section.data[at:offset]))
        at = offset + 4
    return result


def places(data: bytes, fixed: list[tuple[int, bytes]]) -> list[int]:
    offset, longest = max(fixed, key=lambda run: len(run[1]))
    found, at = [], data.find(longest)
    while at >= 0:
        start = at - offset
        if start >= 0 and all(data[start + o:start + o + len(run)] == run for o, run in fixed):
            found.append(start)
        at = data.find(longest, at + 1)
    return found


def functions(object_: coff.Coff, number: int) -> list[tuple[int, int, str]]:
    """(offset, size, name) of each function of a code section."""
    section = object_.sections[number - 1]
    starts = {}
    # In an assembler file a function's inner labels look like static functions, but lack C's underscore.
    assembler = any(s.storage == coff.FILE and b".asm" in s.aux.lower() for s in object_.symbols)
    for symbol in object_.defined(number):
        inner = assembler and not symbol.name.startswith("_")
        if symbol.storage == coff.EXTERNAL or (symbol.type == coff.FUNCTION_TYPE and not inner):
            starts.setdefault(symbol.value, symbol.name)
    order = sorted(starts)
    result = []
    for start, end in zip(order, [*order[1:], section.size]):
        while end > start and section.data[end - 1] in (0x90, 0xCC):
            end -= 1
        result.append((start, end - start, starts[start]))
    return result


def archives() -> tuple[tuple[str, str], ...]:
    """(compiler, path in its folder) of the libraries that the selected program was linked with."""
    more = images.pin().get("libraries", ()) if not images.IS_GAME else ()
    return LIBRARIES + tuple((compiler, path) for compiler, path in more)


def find(image: Pe, low: int, high: int) -> list[Function]:
    if not images.IS_GAME and len(archives()) > len(LIBRARIES):
        return beside(image, low, high)
    data, found, claimed = image.read(low, high - low), [], defaultdict(list)
    for compiler, path in LIBRARIES:
        library = path.rpartition("/")[2]
        for member, body in coff.members(toolchain(compiler) / path):
            object_ = coff.Coff.parse(body, member)
            for number, section in enumerate(object_.sections, 1):
                if not section.code or not section.data:
                    continue
                fixed = runs(section)
                if sum(len(run) for _, run in fixed) >= ENOUGH:
                    for at in places(data, fixed):
                        claimed[at].append((section, library, member, functions(object_, number)))
    end = 0
    for at in sorted(claimed):
        section, library, member, parts = max(claimed[at], key=lambda claim: claim[0].size)
        if at < end:
            continue                    # a short section inside a longer one
        end = at + section.size
        same = [claim for claim in claimed[at] if claim[0].size == section.size]
        known = len({claim[3][0][2] for claim in same}) == 1
        # fs:[__except_list] is relocated too, by zero.
        fields = [fixup.offset for fixup in section.relocations
                  if fixup.kind == coff.DIR32 and fixup.symbol.name != "__except_list"]
        found += [Function(low + at + start, length, name if known else "", library, member,
                           tuple(low + at + o for o in fields if start <= o < start + length))
                  for start, length, name in parts]
    runtime = next(function.rva for function in found if function.name == FIRST)
    return [function for function in found if function.rva >= runtime]


@dataclass(eq=False)
class Section:
    """A code section of a library's object."""
    library: str
    member: str
    compiler: str                           # product/build of its object, `-` without
    order: int                              # among the sections of its object
    section: coff.Section
    fixed: list[tuple[int, bytes]]
    parts: list[tuple[int, int, str]]

    @property
    def weight(self) -> int:
        return sum(len(run) for _, run in self.fixed)

    @property
    def group(self) -> tuple[str, str, str]:
        return self.library, self.member, self.section.name

    def fits(self, data: bytes, at: int) -> bool:
        return 0 <= at <= len(data) - self.section.size and all(data[at + o:at + o + len(run)] == run for o, run in self.fixed)


@dataclass(eq=False)
class Placed:
    at: int                                 # RVA
    section: Section
    how: str
    name: bool = True                       # no other section of other bytes' name could stand here as well


def sections(empty: bool = False) -> list[Section]:
    """The code sections of all objects of the libraries; `empty`: also those that hold nothing and still ask for an alignment."""
    found = []
    for compiler, path in archives():
        for member, body in coff.members(toolchain(compiler) / path):
            object_ = coff.Coff.parse(body, member)
            stamp = next((symbol.value for symbol in object_.symbols if symbol.name == coff.COMPILER), None)
            compiler = "-" if stamp is None else f"{stamp >> 16}/{stamp & 0xFFFF}"
            for number, section in enumerate(object_.sections, 1):
                if section.code and (section.data or empty):
                    found.append(Section(path.rpartition("/")[2], member, compiler, number, section, runs(section),
                                         functions(object_, number)))
    return found


def padding(data: bytes, low: int, high: int) -> bool:
    return 0 <= high - low <= PADDING and all(byte in (0x90, 0xCC) for byte in data[low:high])


def placed(image: Pe, low: int, high: int) -> list[Placed]:
    """The sections of the libraries in [low, high), by address: found by their bytes, by their place, or as one of several alike."""
    data, all_ = image.read(low, high - low), sections()
    claimed = defaultdict(list)
    for section in all_:
        if section.weight >= ENOUGH:
            # A destructor of 28 bytes fits a hundred classes, the toolkit's too: only one place says where a section is.
            found = places(data, section.fixed)
            if len(found) == 1:
                claimed[found[0]].append(section)
    # In front of the libraries the program's own objects hold copies of the C++ library's templates, and of MFC's inline functions.
    ours = {path.rpartition("/")[2] for _, path in LIBRARIES}
    first = min(at for at, claims in claimed.items()
                if any(part[2] == FIRST for claim in claims for part in claim.parts) or any(c.library not in ours for c in claims))
    taken: dict[int, Placed] = {}
    used = bytearray(len(data))

    def take(at: int, section: Section, how: str, name: bool = True) -> None:
        taken[at] = Placed(low + at, section, how, name)
        used[at:at + section.section.size] = b"\1" * section.section.size

    def free(at: int, size: int) -> bool:
        return 0 <= at and at + size <= len(data) and not any(used[at:at + size])

    def named(claims: list[Section]) -> bool:
        return len({claim.parts[0][2] for claim in claims}) == 1

    several = {}
    for at in sorted(at for at in claimed if at >= first):
        size = max(claim.section.size for claim in claimed[at])
        same = [claim for claim in claimed[at] if claim.section.size == size]
        if free(at, size):
            take(at, same[0], BYTES, named(same))
            if len(same) > 1:
                several[at] = same
    # Several objects can hold one function, and several functions the same bytes: the neighbours' object decides.
    order = sorted(taken)
    for index, at in enumerate(order):
        if at in several:
            left = taken[order[index - 1]].section if index else None
            right = next((taken[other].section for other in order[index + 1:] if other not in several), None)
            near = [claim for claim in several[at] if left and claim.group == left.group and claim.order > left.order] \
                or [claim for claim in several[at] if right and claim.group == right.group and claim.order < right.order]
            if near:
                take(at, near[0], BYTES if taken[at].name else PLACE, taken[at].name or named(near))
    # By place: the sections of one object and one name follow each other as in the object.
    groups = defaultdict(list)
    for section in all_:
        groups[section.group].append(section)
    where = {id(found.section): at for at, found in taken.items()}
    for group in groups.values():
        again = True
        while again:
            again = False
            for index, section in enumerate(group):
                if (at := where.get(id(section))) is None:
                    continue
                end = at + section.section.size
                for other in group[index + 1:]:
                    if id(other) in where:
                        break
                    fit = next((end + pad for pad in range(PADDING + 1) if other.weight and other.fits(data, end + pad)
                                and padding(data, end, end + pad) and free(end + pad, other.section.size)), None)
                    if fit is not None:
                        take(fit, other, PLACE)
                        where[id(other)], again = fit, True
                        break
                for other in reversed(group[:index]):
                    if id(other) in where:
                        break
                    size = other.section.size
                    fit = next((at - pad - size for pad in range(PADDING + 1) if other.weight and other.fits(data, at - pad - size)
                                and padding(data, at - pad, at) and free(at - pad - size, size)), None)
                    if fit is not None:
                        take(fit, other, PLACE)
                        where[id(other)], again = fit, True
                        break
    # What is open between two placed sections: every section of the libraries is tried at that address.
    by_byte = defaultdict(list)
    for section in all_:
        if section.weight:
            by_byte[section.fixed[0][1][0] if section.fixed[0][0] == 0 else None].append(section)
    order = sorted(taken)
    for before, after in zip(order, [*order[1:], len(data)]):
        at, left = before + taken[before].section.section.size, taken[before].section
        right = taken[after].section if after in taken else None
        while at < after:
            if data[at] in (0x90, 0xCC) and padding(data, at, min(after, (at + PADDING) & ~PADDING)):
                at = min(after, (at + PADDING) & ~PADDING)
                continue
            fit = [section for section in (*by_byte[data[at]], *by_byte[None])
                   if section.section.size <= after - at and section.fits(data, at)]
            if not fit or (after - before > FAR and not any(s.group in (left.group, right.group if right else None) for s in fit)):
                break
            beside = [section for section in fit if section.group in (left.group, right.group if right else None)]
            heaviest = max(section.weight for section in fit)
            alike = [section for section in fit if section.weight == heaviest]
            if beside:
                chosen = max(beside, key=lambda section: section.weight)
                take(at, chosen, PLACE, len({section.parts[0][2] for section in beside if section.weight == chosen.weight}) == 1)
            else:
                chosen = next((section for section in alike if section.library == left.library), alike[0])
                take(at, chosen, ALIKE, len({section.parts[0][2] for section in alike}) == 1)
            at, left = at + chosen.section.size, chosen
    return [taken[at] for at in sorted(taken)]


def beside(image: Pe, low: int, high: int) -> list[Function]:
    from homm4.census import loading            # it reads the sections by this module
    found = []
    for place in loading.placed(image, low, high):
        section = place.section
        fields = [fixup.offset for fixup in section.section.relocations
                  if fixup.kind == coff.DIR32 and fixup.symbol.name != "__except_list"]
        found += [Function(place.at + start, length, name if place.name else "", section.library,
                           section.member if place.how != ALIKE else "",
                           tuple(place.at + o for o in fields if start <= o < start + length), section.section.name, place.how)
                  for start, length, name in section.parts]
    return found
