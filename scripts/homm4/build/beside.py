"""homm4.build.beside - the linked program laid beside the original by name: what is equal, wherever it stands.

    there    | f | g | ..... | k_table |         f and g have names on both sides. Their fields say where the rest stands: f reads
    here     | g | f | ....... | k_table |       0x9a1234 there and 0x9a1240 here, so k_table is compared there with here, and the
                                                 pointers inside it lead to the next ones

A field is an address that LINK filled in, and it counts by what it means:

    equal       both sides have one name for it. A string, a real number and the record of a class are named by what they hold, and
                the tables of exceptions belong to the one function that refers to them. Type information without a name there is
                equal if all that it holds is, down to the names of the classes
    unknown     it has no name there, but all that refer to it agree on one place in ours
    different   any other

A function counts with all its bytes, the filler behind it included, or not at all: one different field makes it different, one unknown
field makes it unknown. Of data each group of four bytes counts for itself. What nothing equal leads to counts as different.
The names of ours come from LINK's map and the objects it read, those of the original from symbol_names.tsv. The import
tables have theirs from the DLLs and functions that they name.
"""
from __future__ import annotations

import re
import struct
from bisect import bisect_left, bisect_right
from pathlib import Path
from collections import Counter, defaultdict
from collections.abc import Iterator
from typing import NamedTuple

from homm4 import model
from homm4.core import coff, image as images_config, tables, tsv
from homm4.core.pe import Pe

#: `call`, `jmp` and the long conditional jumps, each in front of a distance of 4 bytes.
RELATIVE = re.compile(rb"[\xe8\xe9]|\x0f[\x80-\x8f]", re.S)
#: The name in the record of a class, `??_R0`: two words stand in front of it.
CLASS = re.compile(rb"\.\?A[UVW][^\0]+\0")
#: What is named by its contents, and what belongs to one function.
REAL, TEXT = re.compile(r"__real@(\d+)@"), "??_C@_"
INSIDE = re.compile(r"\$|_?\?\$S|_\$S|__(?:eh|unwind|try|catch|TI|CT)")
TYPE = re.compile(r"\?\?_R[1-4]")
FILLER = 16
DIFFERENT, UNKNOWN, EQUAL = range(3)

Fields = list[tuple[int, int]]          # (RVA there, RVA in ours)
Name = tuple[str, str]                  # the unit of a static or `-`, and the name


def import_names(image: Pe) -> Iterator[tuple[int, str]]:
    """The import tables behind the slots: the record of each DLL, its entries in the lookup table, and the hints with the names."""
    for descriptor, dll, entries in image.import_tables():
        yield descriptor, f"{dll} imports"
        yield image.dword(descriptor + 12), f"{dll} name"
        for lookup, _, name, hint in entries:
            yield lookup, f"{dll} lookup {name}"
            if hint:
                yield hint, f"{dll} hint {name}"


class Piece(NamedTuple):
    """A function or a variable that lies beside ours."""
    rva: int                    # there
    here: int
    size: int
    differs: bool               # apart from the fields
    own: int                    # the verdict on its name
    equal: int                  # bytes
    unknown: int
    doubts: Fields              # the fields without a name there
    wrong: Fields


class OurNames:
    """What stands where in ours. LINK's map has the functions and the public data; from a function whose section it kept, the
    relocations of the object lead to its other sections, and with one address of a section all its names are known.

        a.obj    inline f | k_size          LINK keeps the f of a.obj, so f in the image refers to the k_size of a.obj,
        b.obj    inline f | k_size          and it says nothing about the static variables of b.obj
    """

    def __init__(self, images):
        self.image, self.names = images.ours, defaultdict(set)
        self.sites: list[int] = []                      # where LINK filled in an address, in the sections that are placed
        self.placed: list[tuple[int, int]] = []         # their ends
        self.sections: dict[int, tuple[str, coff.Section]] = {}         # what stands at an address, and the unit that brought it
        public: dict[str, tuple[int, str]] = {}
        static: dict[Name, int] = {}
        for symbol in images.symbols:
            self.names[symbol.rva].add((symbol.object if symbol.static else "-", model.plain(symbol.name)))
            if symbol.static:
                static[symbol.object, symbol.name] = symbol.rva
            else:
                public[symbol.name] = symbol.rva, symbol.object
        for rva, (_, name) in self.image.imports().items():
            self.names[rva].add(("-", f"__imp__{name}"))
        for rva, name in import_names(self.image):
            self.names[rva].add(("-", name))
        for path in sorted(images.objects.glob("[!.]*.obj")):         # a stopped compile leaves `.unit.PID.obj`
            self.follow(path.stem, coff.Coff.read(path), public, static)
        if not images_config.IS_GAME:
            from homm4.build import stingray
            for name in stingray.LIBRARIES:
                if (library := images.folder / name).is_file():
                    for member, body in coff.members(library):
                        self.follow(Path(member).stem, coff.Coff.parse(body, member), public, static)
            # Images kept before the libraries were separated have a single object.
            if (request := images.folder / "stingray.obj").is_file():
                self.follow(request.stem, coff.Coff.read(request), public, static)
        self.sites = sorted(set(self.sites))
        self.placed = sorted(set(self.placed))

    def fields(self, rva: int, size: int) -> set[int] | None:
        """The offsets of the fields in a part of ours, if the objects show them."""
        at = bisect_right(self.placed, (rva, 1 << 32)) - 1
        if at < 0 or rva + size > self.placed[at][1]:
            return None
        return {site - rva for site in self.sites[bisect_left(self.sites, rva):bisect_right(self.sites, rva + size - 4)]}

    def follow(self, unit: str, object_: coff.Coff, public: dict[str, tuple[int, str]], static: dict[Name, int]) -> None:
        open_, homes, others = [], {}, set()
        for symbol in object_.symbols:
            if symbol.section > 0 and symbol.storage in (coff.EXTERNAL, coff.STATIC):
                rva, home = (static.get((unit, symbol.name)), unit) if symbol.storage == coff.STATIC \
                    else public.get(symbol.name, (None, None))
                if home not in (None, unit):
                    others.add(symbol.section)
                if rva is not None:
                    open_.append((symbol.section, rva - symbol.value))
        while open_:
            number, rva = open_.pop()
            section = object_.sections[number - 1]
            if number in homes or not self.fits(section, rva):
                continue
            homes[number] = rva
            self.placed.append((rva, rva + section.size))
            if rva not in self.sections or section.size > self.sections[rva][1].size:
                self.sections[rva] = unit, section
            self.sites += (rva + fixup.offset for fixup in section.relocations if fixup.kind in (coff.DIR32, coff.REL32))
            for fixup in section.relocations:
                target = fixup.symbol
                if fixup.kind not in (coff.DIR32, coff.REL32) or number in others and target.storage != coff.EXTERNAL:
                    continue
                site = rva + fixup.offset
                value = self.image.dword(site) - struct.unpack_from("<I", section.data, fixup.offset)[0]
                place = (value - self.image.base if fixup.kind == coff.DIR32 else value + site + 4) & 0xFFFFFFFF
                if target.section > 0:
                    open_.append((target.section, place - target.value))
                else:
                    self.names[place].add(("-", model.plain(target.name)))
        for symbol in object_.symbols:
            if symbol.section in homes and not symbol.aux and (symbol.storage == coff.EXTERNAL or symbol.section not in others):
                scope = "-" if symbol.storage == coff.EXTERNAL else unit
                self.names[homes[symbol.section] + symbol.value].add((scope, model.plain(symbol.name)))

    def fits(self, section: coff.Section, rva: int) -> bool:
        """Whether the image has this section there: the object may be newer than the image."""
        there = self.image.section_at(rva) if rva >= 0 else None
        if there is None or rva + section.size > there.end:
            return False
        if not section.data:
            return True
        image, own = bytearray(self.image.read(rva, len(section.data))), bytearray(section.data)
        for fixup in section.relocations:
            image[fixup.offset:fixup.offset + 4] = own[fixup.offset:fixup.offset + 4] = bytes(4)
        return image == own


class Beside:
    def __init__(self, images):
        """`images` is link_diff.Images: both programs, and the functions with a name on both sides."""
        self.images, self.theirs, self.ours = images, images.theirs, images.ours
        self.mine = OurNames(images)
        self.names: dict[int, set[Name]] = defaultdict(set)
        for row in tsv.read(images.named):
            if row["kind"] == "data":
                self.names[int(row["rva"], 16)].add((row["scope"], model.plain(row["name"])))
        self.slots = self.theirs.imports()              # the loader fills them: what the file has in them is no field of the program
        for rva, (_, name) in self.slots.items():
            self.names[rva] = {("-", f"__imp__{name}")}
        for rva, name in import_names(self.theirs):
            self.names[rva] = {("-", name)}
        self.descriptors = {descriptor for descriptor, *_ in self.theirs.import_tables()}
        self.slots |= {lookup: (dll, name) for _, dll, entries in self.theirs.import_tables() for lookup, _, name, _ in entries}
        self.size = {function.rva: function.size for function in tables.functions()}
        self.starts, self.absolute = sorted(self.size), tables.relocs()
        self.place = dict(images.place)
        self.back = defaultdict(set, {ours: set(theirs) for ours, theirs in images.back.items()})
        for rva, ours in self.place.items():
            self.back[ours].add(rva)
        self.labels = sorted(self.mine.names)
        self.votes: dict[int, Counter] = defaultdict(Counter)
        self.known: dict[int, int] = {}                 # RVA there -> in ours: data, and the exception code of the functions
        self.lay_by_name()
        self.learn([rva for rva in self.starts if rva in self.place])
        while self.settle():
            for start, size in self.regions():
                self.vote(self.compare(start, self.known[start], size)[1])
                self.vote(self.same_addresses(start, self.known[start], size))
        best: dict[int, int] = {}                       # of two addresses there with one place here, the one with more fields has it
        for rva, here in self.known.items():
            if here not in best or self.votes[rva][here] > self.votes[best[here]][here]:
                best[here] = rva
        self.known = {rva: here for here, rva in best.items()}

    def lay_by_name(self) -> None:
        """What has a name on both sides has its place, whatever the fields say. The record of a class holds its name itself."""
        sides = []
        for image in (self.theirs, self.ours):
            section = image.section(".data")
            sides.append({match[0]: section.rva + match.start() - 8 for match in CLASS.finditer(image.read(section.rva, section.stored))})
        self.classes = [{rva: name for name, rva in side.items()} for side in sides]
        for rva in self.names.keys() & self.classes[0].keys():
            del self.names[rva]
        places = {name: rva for rva, names in self.mine.names.items() for name in names}
        alone = defaultdict(set)
        for (_, name), rva in places.items():
            alone[name].add(rva)
        pairs = [(sides[0][name], sides[1][name]) for name in sides[0].keys() & sides[1].keys()]
        for rva, names in self.names.items():
            for scope, name in names:
                if (scope, name) in places:
                    pairs.append((rva, places[scope, name]))
                elif len(alone[name]) == 1:             # the table of names gives a static its unit only where it has to
                    pairs.append((rva, *alone[name]))
        for rva, here in pairs:
            self.votes[rva][here] = len(self.absolute)  # more than there are fields

    def learn(self, functions: list[int]) -> None:
        for rva in functions:
            self.vote(self.compare(rva, self.place[rva], self.size[rva])[1])

    def vote(self, fields: Fields) -> None:
        for there, here in fields:
            self.votes[there][here] += 1

    def settle(self) -> bool:
        """Take the place that most fields say. A function without a name is known by its callers."""
        new, before = [], len(self.known)
        for rva, places in self.votes.items():
            place = places.most_common(1)[0][0]
            if (owner := self.owner(rva)) is None:
                if self.in_filler(rva):                 # the letters of a text, no address
                    continue
                sides = self.theirs.section_at(rva), self.ours.section_at(place)
                if None not in sides and sides[0].name == sides[1].name:
                    self.known[rva] = place
            elif owner == rva and rva not in self.place:
                self.place[rva] = place
                new.append(rva)
        self.learn(new)
        return bool(new) or len(self.known) > before

    def owner(self, rva: int) -> int | None:
        """The function there that holds the address."""
        at = bisect_right(self.starts, rva) - 1
        return self.starts[at] if at >= 0 and rva < self.starts[at] + self.size[self.starts[at]] else None

    def in_filler(self, rva: int) -> bool:
        """Whether the address stands between two functions there, where only filler is."""
        after = bisect_right(self.starts, rva)
        return 0 < after < len(self.starts) and self.starts[after] - self.starts[after - 1] - self.size[self.starts[after - 1]] < FILLER

    def regions(self) -> Iterator[tuple[int, int]]:
        """What is known there besides functions, each up to the next thing that is known there or has a name in ours."""
        known = sorted(self.known)
        for rva, after in zip(known, [*known[1:], None]):
            here = self.known[rva]
            ends = [self.theirs.section_at(rva).end - rva, self.ours.section_at(here).end - here]
            if after is not None:
                ends.append(after - rva)
            if rva < (edge := (there := self.theirs.section_at(rva)).rva + there.stored):
                ends.append(edge - rva)                                 # .bss begins there, which no figure counts
            if (at := bisect_right(self.labels, here)) < len(self.labels):
                ends.append(self.labels[at] - here)
            if self.theirs.in_text(rva) and (at := bisect_right(self.starts, rva)) < len(self.starts):
                ends.append(self.starts[at] - rva)
            yield rva, min(ends)

    def compare(self, rva: int, here: int, size: int) -> tuple[int, Fields]:
        """How many bytes from `rva` on are equal apart from the fields, and the fields among them."""
        there, ours = self.theirs.section_at(rva), self.ours.section_at(here)
        if ours is None or there.name != ours.name or here + size > ours.end:
            return 0, []
        a, b = self.theirs.read(rva, size), self.ours.read(here, size)
        return (self.code if self.theirs.in_text(rva) else self.data)(rva, here, a, b)

    def code(self, rva: int, here: int, a: bytes, b: bytes) -> tuple[int, Fields]:
        """All bytes or none. The fields also say something if other bytes differ, as long as each address stands at the same offset."""
        fields, covered, x, y = [], set(), bytearray(a), bytearray(b)
        for site in self.absolute[bisect_left(self.absolute, rva):bisect_right(self.absolute, rva + len(a) - 4)]:
            at = site - rva
            covered |= set(range(at, at + 4))
            fields.append(tuple(struct.unpack_from("<I", side, at)[0] - image.base for side, image in ((a, self.theirs), (b, self.ours))))
        sites = self.mine.fields(here, len(a))
        jumps = [(at, tuple(start + at + 4 + struct.unpack_from("<i", side, at)[0] for start, side in ((rva, a), (here, b))))
                 for match in RELATIVE.finditer(a) if (at := match.end()) + 4 <= len(a) and (sites is None or at in sites)]
        jumps.sort(key=lambda jump: jump[1][0] not in self.size)        # the byte of a call may also be the end of something else
        for at, targets in jumps:
            if covered & set(range(at - 1, at + 4)) or not (self.theirs.in_text(targets[0]) and self.ours.in_text(targets[1])):
                continue
            if targets[0] in self.size or a[at:at + 4] != b[at:at + 4]:
                covered |= set(range(at, at + 4))
                fields.append(targets)
        for at in covered:
            x[at] = y[at] = 0
        if x == y:
            return len(a), fields
        alike = sites is not None and all(site - rva in sites for site in self.absolute[bisect_left(self.absolute, rva):
                                                                                        bisect_right(self.absolute, rva + len(a) - 4)])
        return 0, fields if alike else []

    def data(self, rva: int, here: int, a: bytes, b: bytes) -> tuple[int, Fields]:
        """The equal bytes. Where no object of ours says it, two different numbers that are addresses on both sides are a field."""
        fields, equal, sites = [], sum(a[at] == b[at] for at in range(len(a) & ~3, len(a))), self.mine.fields(here, len(a))
        bases = (0, 0) if rva in self.descriptors else (self.theirs.base, self.ours.base)       # the loader adds the base to these
        for at in range(0, len(a) - 3, 4):
            (one,), (other,) = struct.unpack_from("<I", a, at), struct.unpack_from("<I", b, at)
            place, ours = one - bases[0], other - bases[1]
            if 0x1000 <= place < self.theirs.end and 0x1000 <= ours < self.ours.end and (
                    at in sites if sites is not None else one != other or self.has_place(place)):
                fields.append((place, ours))
                equal += 4
            else:
                equal += sum(a[at + n] == b[at + n] for n in range(4))
        return equal, fields

    def same_addresses(self, rva: int, here: int, size: int) -> Fields:
        """Equal numbers that may be addresses, in data that no object of ours explains: they lead on, but `data` does not judge them.
        Inside a section of an object only what has a name counts: the two short numbers 158 and 167 are no address 0xa7009e."""
        if self.theirs.in_text(rva) or self.mine.fields(here, size) is not None:
            return []
        a, b = self.theirs.read(rva, size & ~3), self.ours.read(here, size & ~3)
        numbers = (one - self.theirs.base for (one,), (other,) in zip(struct.iter_unpack("<I", a), struct.iter_unpack("<I", b))
                   if one == other)
        return [(number, number) for number in numbers if 0x1000 <= number < min(self.theirs.end, self.ours.end)
                and (number in self.mine.names or self.mine.fields(number, 1) is None)]

    def has_place(self, rva: int) -> bool:
        return rva in self.known or rva in self.place

    def verdict(self, there: int, here: int) -> int:
        """Whether an address there and one in ours mean the same."""
        if (owner := self.owner(there)) is not None:
            start = here - (there - owner)
            if owner in self.back[start]:
                return EQUAL
            return UNKNOWN if self.place.get(owner) == start and owner not in self.images.place else DIFFERENT
        names = self.mine.names.get(here, set())
        if size := next((size for _, name in names if (size := self.literal(name, here))), 0):
            section = self.theirs.section_at(there)
            return EQUAL if section and there + size <= section.end and self.theirs.read(there, size) == self.ours.read(here, size) \
                else DIFFERENT
        if here in self.classes[1]:
            return EQUAL if self.classes[0].get(there) == self.classes[1][here] else DIFFERENT
        if names and all(INSIDE.match(name) for _, name in names):
            return EQUAL if self.known.get(there) == here else DIFFERENT
        if names and there in self.names:
            return EQUAL if any(self.agree(one, other) for one in self.names[there] for other in names) else DIFFERENT
        if names and all(TYPE.match(name) for _, name in names) and self.same_type(there, here):
            return EQUAL
        if not names and (at := bisect_left(self.labels, here)) and there - (inside := here - self.labels[at - 1]) in self.names:
            return self.verdict(there - inside, here - inside)          # in the middle of a variable
        return UNKNOWN if self.known.get(there) == here else DIFFERENT

    def same_type(self, there: int, here: int) -> bool:
        """Whether type information without a name there holds what ours holds:

            ??_R4 offset, class ---> ??_R3 ---> ??_R2 ---> ??_R1 of each base: place, class ---> ??_R0 with the name
        """
        at = bisect_right(self.mine.placed, (here, 1 << 32)) - 1
        section = self.theirs.section_at(there)
        if at < 0 or self.mine.placed[at][0] != here or section is None or section.name != ".rdata":
            return False
        size = self.mine.placed[at][1] - here
        equal, fields = self.compare(there, here, size)
        return equal == size and all(self.verdict(*field) == EQUAL for field in fields)

    @staticmethod
    def agree(one: Name, other: Name) -> bool:
        """A static has its unit only where the name alone is not enough."""
        return one[1] == other[1] and (one[0] == other[0] or "-" in (one[0], other[0]))

    def literal(self, name: str, here: int) -> int:
        """The size of a string or a real number of ours, 0 for anything else."""
        if match := REAL.match(name):
            return int(match[1])
        if not name.startswith(TEXT):
            return 0
        width = 2 if name.startswith(TEXT + "1") else 1
        return next(at for at in range(width, 1 << 16, width) if not any(self.ours.read(here + at - width, width)))

    def pieces(self) -> Iterator[Piece]:
        """Everything that lies beside something, first the functions."""
        for rva in self.starts:
            if (here := self.place.get(rva)) is None:
                continue
            equal, fields = self.compare(rva, here, self.size[rva])
            if equal:
                equal += self.filler(rva + equal, here + equal)
            yield self.piece(rva, here, self.size[rva], equal, fields, whole=True)
        for rva, size in self.regions():
            here = self.known[rva]
            equal, fields = (size, []) if rva in self.slots else self.compare(rva, here, size)
            yield self.piece(rva, here, size, equal, fields, whole=self.theirs.in_text(rva))

    def piece(self, rva: int, here: int, size: int, equal: int, fields: Fields, whole: bool) -> Piece:
        section, own = self.theirs.section_at(rva), self.verdict(rva, here)
        verdicts = [(field, min(own, self.verdict(*field))) for field in fields]
        doubts = [field for field, verdict in verdicts if verdict == UNKNOWN and own == EQUAL]
        wrong = [field for field, verdict in verdicts if verdict == DIFFERENT and own != DIFFERENT]
        by_verdict = [0, 0, 0]
        if whole:
            by_verdict[min([own, *(verdict for _, verdict in verdicts)])] = equal
        else:
            for _, verdict in verdicts:
                by_verdict[verdict] += 4
            by_verdict[own] += equal - 4 * len(fields)
        if rva >= section.rva + section.stored:         # .bss is not in the file
            by_verdict = [0, 0, 0]
        return Piece(rva, here, size, bool(whole and not equal), own, by_verdict[EQUAL], by_verdict[UNKNOWN], doubts, wrong)

    def measure(self) -> dict[str, list[int]]:
        """section -> its bytes in the file, by verdict"""
        result = {section.name: [section.stored, 0, 0] for section in self.theirs.sections}
        for piece in self.pieces():
            row = result[self.theirs.section_at(piece.rva).name]
            row[EQUAL] += piece.equal
            row[UNKNOWN] += piece.unknown
            row[DIFFERENT] -= piece.equal + piece.unknown
        return result

    def title(self, here: int) -> str:
        return next((name for _, name in sorted(self.mine.names.get(here, ()))), self.images.titles.get(here, "-"))

    def lines(self) -> Iterator[str]:
        """What differs, and what has no name there."""
        base, users = self.theirs.base, Counter()
        yield f"{'section':<10}{'equal':>12}{'unknown':>12}{'different':>12}"
        for name, row in self.measure().items():
            yield f"{name:<10}" + "".join(f"{row[verdict]:>12,}" for verdict in (EQUAL, UNKNOWN, DIFFERENT))
        for piece in self.pieces():
            users.update(piece.doubts)
            if piece.own == DIFFERENT or piece.differs or piece.wrong:
                yield (f"  {piece.rva + base:#x} {piece.size:>6} {self.title(piece.here)[:90]}: "
                       + ("another name" if piece.own == DIFFERENT else "other bytes" if piece.differs else
                          f"{len(piece.wrong)} fields, the first {piece.wrong[0][0] + base:#x} for {self.title(piece.wrong[0][1])[:60]}"))
        for rva in self.starts:
            if rva not in self.place:
                yield f"  {rva + base:#x} {self.size[rva]:>6} missing"
        yield "without a name there, with the number of the functions and tables that refer to it:"
        for (there, here), count in sorted(users.items()):
            yield f"  {there + base:#x} {count:>5} {self.title(here)}"

    def filler(self, rva: int, here: int) -> int:
        """What LINK or the compiler put behind a function, up to the next one."""
        size = min(-rva % FILLER, self.theirs.text.end - rva, self.ours.text.end - here)
        after = bisect_left(self.starts, rva)
        if after < len(self.starts) and self.starts[after] < rva + size:
            size = self.starts[after] - rva
        a, b = self.theirs.read(rva, size), self.ours.read(here, size)
        return size if a == b and len(set(a)) <= 1 else 0
