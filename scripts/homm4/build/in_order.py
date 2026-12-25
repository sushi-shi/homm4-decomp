"""homm4.build.in_order - our data at the places of the original: what would still differ if the order were right.

    ours, as LINK put it        | b 8 | a 12 | . 8 | c 4 |      every section of our objects goes to the address that its names have
    at the original's places    | a 12 | b 8 | . 8 | c 4 |      in the original (homm4.build.beside), and each address in it is
    the original                | a 12 | b 8 | . 8 | c 4 |      translated: what is not equal then does not come from the order

LINK puts the sections one behind the other, each at the next multiple of its alignment. So the addresses of the original prove the
sizes, too: a variable that is missing or has another length leaves a gap or an overlap behind it. This holds for .bss, which has no
bytes to compare, and for what nothing refers to: a section that every object brings along (`.` above, often k_pi) goes into the gap
between its neighbours, if it fills it to the byte.

    fold        a virtual table has another of several equal functions
    bit         the mark for a base that a class has twice, in ??_R3. One class of an object has it at most, and which one follows
                from the addresses of the classes in the compiler, as the order of the type information does
                (docs/matching/README.md, "What the order of code and data says")
    mixed       the variables of one unit stand in another order in .bss, which follows from their names
    gap         there is more or less room between two sections than ours need
    imports     LINK lists the functions of a DLL by the function of an object that uses them first: the functions from the last to the
                first, and inside a function in the order of its code. Functions that LINK drops count, too, so this says something of
                a function that the original does not have any more
    left over   a section of ours that has no place there: one unit brings a constant that it does not have in the original
    contents    everything else. It is a mistake of ours, also where the function itself is exact: the table of its exception
                handlers shows the order of two equal cleanups, and so which of two branches the source has first

The libraries' objects are laid, too. What is cut out of the original counts for nothing (config/retail/stand-ins.tsv).
"""
from __future__ import annotations

import struct
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from collections.abc import Iterator
from difflib import SequenceMatcher
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build import vendor
from homm4.build.beside import EQUAL, Beside
from homm4.compile import cc
from homm4.core import coff

SECTIONS = (".rdata", ".data", ".bss")
AMBIGUOUS = 4                           # of the attributes at the offset 4 of ??_R3
IMPORTS = (".idata$2", ".idata$4", ".idata$5")
LARGEST = 32                            # LINK aligns a common variable to its size, but not to more


class Part(NamedTuple):
    """A section of an object of ours, or a common variable."""
    here: int                           # the RVA in our image, -1 if nothing refers to it
    size: int
    align: int
    unit: str
    data: bytes = b""                   # only where nothing refers to it
    fields: tuple[tuple[int, str], ...] = ()
    name: str = "-"


class Finding(NamedTuple):
    cause: str
    there: int
    size: int
    unit: str
    text: str


def round_up(value: int, align: int) -> int:
    return -(-value // align) * align


class InOrder:
    def __init__(self, beside: Beside, folder: Path, objects: Path = cc.BASE):
        """`folder` is the one of the link, with the response file and the libraries that we make."""
        self.beside, self.theirs, self.ours = beside, beside.theirs, beside.ours
        self.units = [Path(line.strip().replace("\\", "/")).stem for line in (folder / "heroes4.rsp").read_text().splitlines()
                      if line.strip().endswith(".obj")]
        self.rank = {unit: at for at, unit in enumerate(self.units)}
        self.symbols = beside.images.symbols
        self.common: dict[str, Part] = {}
        self.read_libraries(folder)
        self.parts = self.outermost()
        self.starts = sorted(self.parts)
        self.back: dict[int, set[int]] = defaultdict(set)
        for there, here in beside.known.items():
            self.back[here].add(there)
        self.functions = defaultdict(set, {here: set(there) for here, there in beside.back.items()})
        for there, here in beside.place.items():
            self.functions[here].add(there)
        self.entries = sorted(self.functions)
        self.moved: dict[int, int] = {}                 # the RVA of a part in ours -> its place in the original
        self.same: list[tuple[int, int, int]] = []      # what has no name and looks as ours: the RVA in ours, and from where to where there
        self.mixed: dict[int, int] = {}                 # a part whose variables have another order there -> where the last one ends
        self.loose: dict[str, list[Part]] = defaultdict(list)
        self.place()
        self.read_objects(objects, folder)
        self.findings: list[Finding] = []
        self.count: dict[str, Counter] = defaultdict(Counter)
        self.cut = [(part.start, part.end) for parts in vendor.stand_ins().values() for part in parts]
        self.shuffled = self.check_imports()
        self.check(self.lay())
        self.report_left()

    def read_libraries(self, folder: Path) -> None:
        """Find the sections of the libraries' objects, as homm4.build.beside does it for those of the game."""
        mine = self.beside.mine
        used = {(symbol.library.lower(), symbol.object) for symbol in self.symbols if symbol.library != "-"}
        public = {symbol.name: (symbol.rva, symbol.object) for symbol in self.symbols if not symbol.static}
        self.public = {name: rva for name, (rva, _) in public.items()}
        static = {(symbol.object, symbol.name): symbol.rva for symbol in self.symbols if symbol.static}
        files = {file.stem.lower(): file for place in (*reversed(vendor.places()), folder) for file in place.iterdir()
                 if file.suffix.lower() == ".lib"}
        for library in sorted({library for library, _ in used}):
            for name, body in coff.members(files[library]):
                unit = name.removesuffix(".obj")
                if (library, unit) in used and body[2:4] != b"\xff\xff":        # a short import has no sections
                    object_ = coff.Coff.parse(body, name)
                    mine.follow(unit, object_, public, static)
                    self.read_common(unit, object_)
        mine.sites, mine.placed = sorted(set(mine.sites)), sorted(set(mine.placed))

    def read_common(self, unit: str, object_: coff.Coff) -> None:
        for symbol in object_.symbols:
            if symbol.common and symbol.name in self.public:
                size = max(symbol.value, self.common[symbol.name].size if symbol.name in self.common else 0)
                self.common[symbol.name] = Part(self.public[symbol.name], size, min(LARGEST, 1 << (size - 1).bit_length()), unit)

    def outermost(self) -> dict[int, Part]:
        """The sections by address. A section that stands inside another one is a part of it, read twice."""
        found: dict[int, Part] = {}
        end = 0
        for rva, (unit, section) in sorted(self.beside.mine.sections.items(), key=lambda item: (item[0], -item[1][1].size)):
            if section.size and self.where(self.ours, rva) in SECTIONS and rva + section.size > end:
                found[rva] = Part(rva, section.size, section.align, unit, name=section.name)
                end = rva + section.size
        return found

    @staticmethod
    def where(image, rva: int) -> str | None:
        """The section of an address, with .bss apart from .data."""
        section = image.section_at(rva)
        if section is None:
            return None
        return ".bss" if section.name == ".data" and rva >= section.rva + section.stored else section.name

    def place(self) -> None:
        """Most names of a part say where it stands there. What no name is known of is loose."""
        known = sorted(self.back)
        for here, part in self.parts.items():
            votes = Counter(there - at for at in known[bisect_left(known, here):bisect_left(known, here + part.size)]
                            for there in self.back[at])
            if len(votes) > 1 and self.where(self.ours, here) == ".bss":
                labels = [at for at in self.beside.labels[bisect_left(self.beside.labels, here):] if at < here + part.size]
                ends = [there + after - at for at, after in zip(labels, [*labels[1:], here + part.size]) for there in self.back[at]]
                self.moved[here], self.mixed[here] = min(there for at in labels for there in self.back[at]), max(ends)
            elif votes:
                self.moved[here] = here + votes.most_common(1)[0][0]
            elif part.unit in self.rank and (section := self.where(self.ours, here)) != ".bss":
                fields = tuple((at, "") for at in sorted(self.beside.mine.fields(here, part.size) or ()))
                self.loose[section].append(part._replace(data=self.ours.read(here, part.size), fields=fields))

    def read_objects(self, objects: Path, folder: Path) -> None:
        """What LINK keeps of an object although nothing refers to it, and the common variables."""
        placed = {(unit, section.name) for unit, section in self.beside.mine.sections.values() if not section.once}
        self.named = defaultdict(set)
        for here, names in self.beside.mine.names.items():
            for _, name in names:
                self.named[name].add(here)
        for unit in self.units:
            path = next((path for place in (objects, folder) if (path := place / f"{unit}.obj").is_file()), None)
            if path is None:
                continue
            object_ = coff.Coff.read(path)
            for section in object_.sections:
                if section.name in (".rdata", ".data") and section.size and not section.once and (unit, section.name) not in placed:
                    fields = tuple((fixup.offset, model.plain(fixup.symbol.name)) for fixup in section.relocations)
                    self.loose[section.name].append(Part(-1, section.size, section.align, unit, bytes(section.data), fields))
            self.read_common(unit, object_)
        for part in self.common.values():
            if part.here in self.back and part.here not in self.parts:
                self.parts[part.here], self.moved[part.here] = part, min(self.back[part.here])
        self.starts = sorted(self.parts)
        for parts in self.loose.values():
            parts.sort(key=lambda part: self.rank[part.unit])

    def translate(self, here: int) -> set[int]:
        """Where a thing of ours stands in the original. A function that LINK folded has several places."""
        if self.ours.in_text(here):
            if not (at := bisect_right(self.entries, here)):
                return set()
            start = self.entries[at - 1]
            return {there + here - start for there in self.functions[start]}
        if here in self.back:
            return self.back[here]
        at = bisect_right(self.starts, here) - 1
        start = self.starts[at] if at >= 0 else 0
        if start in self.moved and here <= start + self.parts[start].size:
            return {self.moved[start] + here - start}
        return {low + here - start for start, low, high in self.same if start <= here < start + high - low}

    def lay(self) -> list[tuple[int, Part]]:
        """The parts in the order of the original, the loose ones put into their gaps."""
        rows = sorted((there, self.parts[here]) for here, there in self.moved.items()
                      if (place := self.theirs.section_at(there)) and place.name == self.ours.section_at(here).name)
        result, taken = [], defaultdict(set)
        self.gaps: list[tuple[int, int, list[str]]] = []        # the ranks of two neighbours, and whose loose parts stand between them
        for there, part in rows:
            section = self.where(self.theirs, there)
            if result and self.theirs.section_at(result[-1][0]) is self.theirs.section_at(there):
                last = result[-1][1]
                end = result[-1][0] + last.size
                if part.here in self.mixed:             # the compiler's own variables in front have no name
                    there = round_up(end, part.align)
                    part = part._replace(size=self.mixed[part.here] - there)
                    self.findings.append(Finding("mixed", there, part.size, part.unit,
                                                 f"{self.parts[part.here].size} bytes in ours, the variables stand in another order"))
                elif there + part.size <= end:          # folded: two names, one place
                    continue
                if section != ".bss" and (round_up(end, part.align) != there or any(self.theirs.read(end, there - end))):
                    found = self.fill(section, taken[section], end, there, last.unit, part) or ()
                    units = [self.loose[section][at].unit for _, at in found]
                    self.gaps.append((self.rank.get(last.unit, 0), self.rank.get(part.unit, 0), units))
                    for place, at in found:
                        taken[section].add(at)
                        loose = self.loose[section][at]
                        if loose.here >= 0:
                            self.moved[loose.here] = place
                        result.append((place, loose))
            result.append((there, part))
        self.left = [(section, part) for section, parts in self.loose.items() for at, part in enumerate(parts) if at not in taken[section]]
        return result

    def fill(self, section: str, taken: set[int], low: int, high: int, before: str, after: Part) -> list[tuple[int, int]] | None:
        """(place, number) of loose parts that go exactly from `low` to `high`: of the units behind `before`, up to that of `after`."""
        first, last = self.rank.get(before, len(self.units)), self.rank.get(after.unit, len(self.units))
        parts = self.loose[section]

        def go(end: int, start: int, open_: int) -> list[tuple[int, int]] | None:
            if round_up(end, after.align) == high and not any(self.theirs.read(end, high - end)):
                return []
            for at in range(start, len(parts) if open_ else 0):
                part, place = parts[at], round_up(end, parts[at].align)
                rank = self.rank[part.unit]
                if rank > last:
                    break
                if at in taken or rank < first or rank == first and part.here < 0 or place + part.size > high \
                        or any(self.theirs.read(end, place - end)) or not self.agrees(part, place):
                    continue
                if (rest := go(place + part.size, at + 1, open_ - 1)) is not None:
                    return [(place, at), *rest]
            return None
        return go(low, 0, 8)

    def agrees(self, part: Part, place: int) -> bool:
        """Whether the original has the bytes of a loose part there, its addresses translated."""
        ours, theirs = bytearray(part.data), self.theirs.read(place, part.size)
        for at, name in part.fields:
            field = struct.unpack_from("<I", theirs, at)[0] - self.theirs.base
            heres = self.named[name] if name else {struct.unpack_from("<I", ours, at)[0] - self.ours.base}
            inside = {place + here - part.here for here in heres if part.here <= here < part.here + part.size}
            if heres and field not in inside and not any(field in self.translate(here) for here in heres):
                return False
            ours[at:at + 4] = theirs[at:at + 4]
        return ours == theirs

    def check(self, rows: list[tuple[int, Part]]) -> None:
        inside: dict[str, list[tuple[int, Part]]] = defaultdict(list)
        for there, part in rows:
            inside[self.theirs.section_at(there).name].append((there, part))
        for name, laid in inside.items():               # .bss begins on the last page of .data
            theirs, ours = self.theirs.section(name), self.ours.section(name)
            laid = [(theirs.rva, Part(ours.rva, 0, 1, "the start")), *laid, (theirs.end, Part(ours.end, 0, 1, "the end"))]
            for (there, part), (after, next_) in zip(laid, laid[1:]):
                section = self.where(self.theirs, there)
                self.count[section]["laid"] += part.size
                if section != ".bss" and part.here >= 0:
                    self.compare(there, part)
                self.between(self.where(self.theirs, there + part.size) or section, there + part.size, after, part, next_)

    def check_imports(self) -> set[str]:
        """The DLLs whose functions stand in another order."""
        shuffled = set()
        for (_, dll, theirs), (_, _, ours) in zip(self.theirs.import_tables(), self.ours.import_tables()):
            there, here = ([name for _, _, name, _ in entries] for entries in (theirs, ours))
            blocks = SequenceMatcher(None, there, here, False).get_matching_blocks()
            stay = {name for start, _, size in blocks for name in there[start:start + size]}
            for at, name in enumerate(there):
                if name not in stay:
                    shuffled.add(dll)
                    before = there[at - 1] if at else "nothing"
                    place = "is missing" if name not in here else f"behind {here[here.index(name) - 1] if here[0] != name else 'nothing'}"
                    self.findings.append(Finding("imports", theirs[at][1], 4, dll, f"{name} stands behind {before} there, {place} here"))
        return shuffled

    def between(self, section: str, end: int, after: int, part: Part, next_: Part) -> None:
        """What stands between two parts there."""
        wanted = round_up(end, next_.align)
        if any(low < after and end < high for low, high in self.cut):
            self.count[section]["cut out"] += max(0, after - end)
        elif wanted == after and (section == ".bss" or not any(self.theirs.read(end, after - end))):
            self.count[section]["filler"] += after - end
        elif (here := self.as_ours(end, after, part, next_, section)) is not None:
            self.count[section]["as ours"] += after - end
            self.same.append((here, end, after))
        elif self.shuffled and ".dll" in part.unit.lower() and next_.here - part.here - part.size == after - end:
            # the address table, or the names behind it
            ours = self.ours.read(part.here + part.size, after - end)
            bad = sum(one != other for one, other in zip(self.theirs.read(end, after - end), ours))
            self.count[section]["different"] += bad
            self.count[section]["as ours"] += after - end - bad
        else:
            self.count[section]["gap"] += abs(after - wanted)
            text = f"{self.title(part)}, then {next_.unit} {self.title(next_)}"
            self.findings.append(Finding("gap", end, after - wanted, part.unit, text))

    def report_left(self) -> None:
        """Which of several units with the same constant has it too many cannot be told: it is one between two neighbours."""
        for section, part in self.left:
            places = (place for _, low, high in self.same for place in range(round_up(low, part.align), high - part.size + 1, part.align))
            if any(self.agrees(part, place) for place in places):
                continue
            others = [unit for low, high, units in self.gaps if low <= self.rank[part.unit] <= high for unit in units if unit != part.unit]
            self.findings.append(Finding("left over", 0, part.size, part.unit, f"{section} {part.data[:16].hex(' ', 4)}"
                                         + "".join(f", or {unit}" for unit in others)))

    def as_ours(self, low: int, high: int, before: Part, after: Part, section: str) -> int | None:
        """Where ours has the same, behind the one neighbour or in front of the other. No name is known of it, but it is there."""
        size = high - low
        if size <= 0:
            return None
        if section == ".bss":
            return before.here + before.size if after.here - before.here - before.size == size else None
        theirs = self.theirs.read(low, size)
        for here in (before.here + before.size, after.here - size):
            ours = bytearray(self.ours.read(here, size))
            for at in range(-low % 4, size - 3, 4):
                (field,), (own,) = struct.unpack_from("<I", theirs, at), struct.unpack_from("<I", ours, at)
                for base, other in ((self.theirs.base, self.ours.base), (0, 0)):        # the import tables hold RVAs
                    inside = {low + own - other - here} if here <= own - other < here + size else set()
                    if 0x1000 <= own - other < self.ours.end and field - base in inside | self.translate(own - other):
                        ours[at:at + 4] = theirs[at:at + 4]
            if ours == theirs:
                return here
        return None

    def compare(self, there: int, part: Part) -> None:
        theirs, ours, bad = self.theirs.read(there, part.size), bytearray(self.ours.read(part.here, part.size)), []
        section, sites = self.where(self.theirs, there), self.beside.mine.fields(part.here, part.size) or ()
        bases = self.theirs.base, self.ours.base
        if part.name in IMPORTS:                        # nothing but RVAs, zeros and numbers of functions
            bases, sites = (0, 0), [at for at in range(0, part.size, 4) if any(ours[at:at + 4]) and not ours[at + 3] & 0x80]
        for at in sorted(sites):
            field, own = (struct.unpack_from("<I", side, at)[0] - base for side, base in ((theirs, bases[0]), (ours, bases[1])))
            if field not in self.translate(own):
                bad.append((at, field, own))
            ours[at:at + 4] = theirs[at:at + 4]
        for at, field, own in bad:
            cause = "fold" if self.same_function(field, own) else "contents"
            self.findings.append(Finding(cause, there + at, 4, part.unit, f"{self.title(part)}: {field + self.theirs.base:#x} there, "
                                         f"{self.beside.title(own)[:80]} here"))
        wrong = [at for at in range(part.size) if ours[at] != theirs[at]]
        self.count[section]["different"] += len(wrong) + 4 * len(bad)
        if wrong:
            bit = self.title(part).startswith("??_R3") and wrong == [4] and ours[4] ^ theirs[4] == AMBIGUOUS
            at = wrong[0] & ~3
            self.findings.append(Finding("bit" if bit else "contents", there + wrong[0], len(wrong), part.unit, f"{self.title(part)}: "
                                         f"{theirs[at:at + 12].hex(' ', 4)} there, {ours[at:at + 12].hex(' ', 4)} here"))

    def same_function(self, there: int, here: int) -> bool:
        if there not in self.beside.size or not self.ours.in_text(here):
            return False
        equal, fields = self.beside.compare(there, here, self.beside.size[there])
        return equal > 0 and all(self.beside.verdict(*field) == EQUAL for field in fields)

    def title(self, part: Part) -> str:
        """Its first name, which a virtual table has behind the pointer to its type information."""
        if part.here < 0:
            return part.data[:16].hex(" ", 4)
        labels = self.beside.labels
        at = bisect_left(labels, part.here)
        return self.beside.title(labels[at] if at < len(labels) and labels[at] < part.here + part.size else part.here)

    def lines(self) -> Iterator[str]:
        columns = ("laid", "filler", "as ours", "cut out", "gap", "different")
        yield f"{'section':<10}" + "".join(f"{column:>12}" for column in columns)
        for section in SECTIONS:
            yield f"{section:<10}" + "".join(f"{self.count[section][column]:>12,}" for column in columns)
        for finding in sorted(self.findings):
            yield (f"  {finding.cause:<10}" + (f"{finding.there + self.theirs.base:#x}" if finding.there else f"{'-':<8}")
                   + f"{finding.size:>6} {finding.unit}: {finding.text}")
