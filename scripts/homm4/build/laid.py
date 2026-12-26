"""homm4.build.laid - our image with each thing at the place that it has in the original: what is really wrong in the file.

    ours            | f | g | k |       LINK put f in front of g, so g and everything behind it differ from the original, and with
    laid            | g | f | k |       them every address of them
    the original    | g | f | k |       here only the third byte of k differs

Every section of our objects and of the libraries goes to the address that its names have in the original, and each address in it is
translated: it leads to the same thing there. LINK's filler goes between them. The file that comes out is compared byte for byte with
the original as LINK wrote it (homm4.core.post_link, and the resources of the disc copy). Whatever differs then does not come from the
order. The data are laid by homm4.build.in_order, .text here.

    mistake     other bytes in a function, or an address in it that leads to something else: it is not exact
    order       an address leads to another of several equal adjustors, because LINK merged them on one side only
    choice      the same with any other function
    missing     nothing of ours belongs there
    length      a field of the header that LINK calculates from the length of a section, or from what stands in it
    header      any other field of the header

and `bit`, `imports`, `mixed`, `gap`, `left over` and `contents` of homm4.build.in_order. Some have no byte in the file that differs,
but they are wrong, too: what moves the things behind them is a length. So is a section of ours that has no place there, `only ours`,
and two of ours with one place, `one there`: LINK merged them in the original.

Each byte of the file has one source, and the sums are printed:

    laid        ours, from an object, a library, the header or the resources, with its addresses translated
    filler      LINK's between two sections, and zeros behind the last one
    contents    ours, but no name leads there: it was looked for between its neighbours and has the original's bytes
    cut out     the original's own, for a stand-in (config/retail/stand-ins.tsv). It proves nothing

A section of .text without a name goes into a gap of its length between the things of its unit, whatever it contains: the cleanups of a
function that is not exact. Two things are not decided, and they are counted by themselves: an address of a function that LINK merged in
ours and not in the original, which has several places there, and an address in `contents` that leads to something without a name in ours.
"""
from __future__ import annotations

import struct
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
from collections.abc import Iterator

from homm4.build.beside import Beside
from homm4.build.in_order import IMPORTS, Finding, InOrder, Part, round_up
from homm4.core import coff
from homm4.match import link_state

FILLER = 0xCC                           # LINK's between two sections of .text
FIRST = 0x1000                          # the RVA of the first section, and the length of the header in the file
#: Where a byte of the file comes from.
LAID, CONTENTS, CUT = 1, 2, 3           # 0 is filler
SOURCES = {LAID: "laid", 0: "filler", CONTENTS: "contents", CUT: "cut out"}
JUMP = b"\xff\x25"                      # what a DLL's import library has for a function: jmp dword ptr [slot]
#: The fields of the optional header that follow from the sections: offset, size, name. Behind them come the directories, then the
#: sections, each with its length in memory, its address, its length in the file, and its place there.
LENGTHS = {4: "SizeOfCode", 8: "SizeOfInitializedData", 12: "SizeOfUninitializedData", 16: "AddressOfEntryPoint", 24: "BaseOfData",
           56: "SizeOfImage"}
DIRECTORIES, OPTIONAL = 96, 24
SECTION_HEADER, SECTION_FIELDS = 40, {8: "VirtualSize", 12: "VirtualAddress", 16: "SizeOfRawData", 20: "PointerToRawData"}

Field = tuple[int, bool]                # its offset in a section, and whether it counts from its own end


class Laid:
    def __init__(self, beside: Beside):
        self.beside, self.theirs, self.ours = beside, beside.theirs, beside.ours
        self.data = InOrder(beside)
        self.sections = beside.mine.sections
        self.findings: list[Finding] = list(self.data.findings)
        self.parts = self.data.outermost((".text",))
        self.starts = sorted(self.parts)
        self.parts |= {here: Part(here, 6, 2, beside.images.home.get(here, "-"), name="jmp") for here in beside.place.values()
                       if self.ours.read(here, 2) == JUMP and not self.inside(here)}
        self.starts = sorted(self.parts)
        self.places = self.find_places()
        text = self.theirs.text
        self.code = bytearray([FILLER]) * text.size
        self.known = bytearray(text.size)               # where something of ours stands
        self.open: list[tuple[int, int]] = []           # addresses with several places, and where they lead there
        self.nameless: list[int] = []                   # addresses in `contents` that lead to nothing with a name in ours
        self.lay_code()
        self.fill_gaps()
        self.check_room()
        self.original = link_state.original(self.theirs, self.ours)
        self.file = self.join()
        self.rows = self.explain()

    # .text

    def inside(self, here: int) -> Part | None:
        """The section of ours that holds an address of .text."""
        at = bisect_right(self.starts, here) - 1
        return part if at >= 0 and here < (part := self.parts[self.starts[at]]).here + part.size else None

    def find_places(self) -> dict[int, set[int]]:
        """Where each section of .text stands there. What LINK merged in ours and not in the original has several places."""
        found, votes = defaultdict(set), defaultdict(Counter)
        for here, places in self.data.functions.items():
            if here in self.parts:
                found[here] |= places
        for here, places in self.data.back.items():
            if self.ours.in_text(here) and (part := self.inside(here)):
                votes[part.here].update(there - here + part.here for there in places)
        for here, places in self.data.functions.items():
            if (part := self.inside(here)) and part.here not in found:
                votes[part.here].update(there - here + part.here for there in places)
        for here, places in votes.items():
            if here not in found:
                found[here].add(places.most_common(1)[0][0])
        return {here: {there for there in places if self.theirs.in_text(there)} for here, places in found.items()}

    def translate(self, here: int) -> set[int]:
        """Where a thing of ours stands there. The end of a section counts as a part of it."""
        if not self.ours.in_text(here):
            return self.data.translate(here)
        at = bisect_right(self.starts, here) - 1
        start = self.starts[at] if at >= 0 else 0
        if self.places.get(start) and here <= start + self.parts[start].size:
            return {there + here - start for there in self.places[start]}
        return self.data.translate(here)

    def fields(self, part: Part) -> list[Field]:
        if part.name == "jmp":
            return [(2, False)]
        if part.here not in self.sections:              # a common variable
            return []
        return [(fixup.offset, fixup.kind == coff.REL32) for fixup in self.sections[part.here][1].relocations
                if fixup.kind in (coff.DIR32, coff.REL32)]

    def turn(self, part: Part, there: int, fields: list[Field], bases: tuple[int, int]) -> tuple[bytearray, list[tuple[int, int, int]]]:
        """A section of ours with its addresses translated, and (offset, address there, in ours) of those that lead elsewhere there."""
        data, original, wrong = bytearray(self.ours.read(part.here, part.size)), self.theirs.read(there, part.size), []
        for at, relative in fields:
            (own,), (field,) = struct.unpack_from("<I", data, at), struct.unpack_from("<I", original, at)
            here = (own + part.here + at + 4 if relative else own - bases[1]) & 0xFFFFFFFF
            if not relative and not FIRST <= here < self.ours.end:       # an absolute symbol, __except_list: a number like any other
                continue
            leads = (field + there + at + 4 if relative else field - bases[0]) & 0xFFFFFFFF
            places = self.translate(here)
            if leads in places:
                if len(places) > 1:
                    self.open.append((there + at, leads))
                data[at:at + 4] = original[at:at + 4]
                continue
            wrong.append((at, leads, here))
            place = min(places, default=here)
            struct.pack_into("<I", data, at, (place - there - at - 4 if relative else place + bases[0]) & 0xFFFFFFFF)
        return data, wrong

    def lay_code(self) -> None:
        for here in self.starts:
            for there in sorted(self.places.get(here, ())):
                self.lay(self.parts[here], there)

    def lay(self, part: Part, there: int) -> None:
        data, wrong = self.turn(part, there, self.fields(part), (self.theirs.base, self.ours.base))
        start, title = there - self.theirs.text.rva, self.beside.title(part.here)
        self.code[start:start + len(data)] = data
        self.known[start:start + len(data)] = b"\1" * len(data)
        original = self.theirs.read(there, part.size)
        other, known = [], set()
        for at, leads, here in wrong:
            if cause := self.data.same_function(leads, here):
                known |= set(range(at, at + 4))
                self.findings.append(Finding(cause, there + at, 4, part.unit, f"{title}: {leads + self.theirs.base:#x} there, "
                                             f"{self.beside.title(here)[:80]} here"))
            else:
                other.append((at, here))
        if places := [at for at in range(part.size) if data[at] != original[at] and at not in known]:
            first = places[0]
            leads = "".join(f", {self.beside.title(here)[:80]} at {there + at + self.theirs.base:#x}" for at, here in other[:1])
            self.findings.append(Finding("mistake", there + first, places[-1] + 1 - first, part.unit, f"{title}: "
                                         f"{original[first:first + 12].hex(' ', 4)} there, {data[first:first + 12].hex(' ', 4)} here"
                                         + (f"; {len(other)} addresses lead elsewhere{leads}" if other else "")))

    def gaps(self) -> Iterator[tuple[int, int]]:
        """What nothing of ours covers in .text, without the filler in front."""
        text = self.theirs.text
        at = self.known.find(0)
        while at >= 0:
            end = self.known.find(1, at)
            end = len(self.known) if end < 0 else end
            original = self.theirs.read(text.rva + at, end - at)
            used = original.strip(bytes([FILLER, 0]))
            if used:
                start = at + original.index(used)
                yield text.rva + start, text.rva + start + len(used)
            at = self.known.find(0, end)

    def fill_gaps(self) -> None:
        """A section that no name leads to goes into the first gap of its length between the things of its unit."""
        open_ = [self.parts[here] for here in self.starts if not self.places.get(here)]
        laid = sorted((there, self.parts[here].unit) for here, places in self.places.items() for there in places)
        for low, high in list(self.gaps()):
            at = bisect_right(laid, (low, ""))
            units = [unit for _, unit in laid[max(0, at - 1):at + 1]]
            ranks = [self.data.rank.get(unit, len(self.data.rank)) for unit in units]
            part = next((part for part in open_ if part.size == high - low and low % part.align == 0 and
                         (part.unit in units or min(ranks) <= self.data.rank.get(part.unit, -1) <= max(ranks))), None)
            if part:
                open_.remove(part)
                self.places[part.here] = {low}
                self.lay(part, low)
        for part in open_:
            self.findings.append(Finding("only ours", 0, part.size, part.unit, f".text {self.beside.title(part.here)}"))
        for low, high in self.gaps():
            self.findings.append(Finding("missing", low, high - low, "-", self.theirs.read(low, min(high - low, 16)).hex(" ", 4)))

    def check_room(self) -> None:
        """LINK puts a section at the next multiple of its alignment. The original proves that the lengths are right, or not."""
        laid = defaultdict(list)
        for here, places in self.places.items():
            for there in places:
                laid[there].append(self.parts[here])
        for there, parts in laid.items():
            for part in parts[1:]:
                self.findings.append(Finding("one there", there, part.size, part.unit, f"{self.beside.title(part.here)} and "
                                             f"{parts[0].unit} {self.beside.title(parts[0].here)}"))
        order = sorted((there, max(parts, key=lambda part: part.size)) for there, parts in laid.items())
        for (there, part), (after, next_) in zip(order, order[1:]):
            if after != (wanted := round_up(there + part.size, next_.align)):
                self.findings.append(Finding("gap", there + part.size, after - wanted, part.unit, f"{self.beside.title(part.here)}, then "
                                             f"{next_.unit} {self.beside.title(next_.here)}"))

    # the file

    def join(self) -> bytearray:
        """The header and the resources are ours as they are, the other sections are laid."""
        size = max(len(self.original), len(self.ours.data))
        file, self.sources = bytearray(self.ours.data.ljust(size, b"\0")), bytearray([LAID]) * size
        for section in self.theirs.sections:
            if section.name != ".rsrc":
                file[section.raw:section.raw + section.raw_size] = self.sources[section.raw:section.raw + section.raw_size] \
                    = bytes(section.raw_size)
        text = self.theirs.text
        file[text.raw:text.raw + text.size] = self.code
        self.sources[text.raw:text.raw + text.size] = self.known
        for there, part in self.data.rows:
            if self.data.where(self.theirs, there) in (".rdata", ".data"):
                self.write(file, there, self.of_part(there, part), LAID if part.here >= 0 else CONTENTS)
                self.nameless += [there + at for at, name in part.fields if part.here < 0 and not self.data.named[name]]
        for here, there, end in self.data.same:
            if self.data.where(self.theirs, there) in (".rdata", ".data"):
                self.write(file, there, self.theirs.read(there, end - there), CONTENTS)
        for here, there, end in self.data.shuffled_tables:
            self.findings.append(Finding("imports", there, end - there, "-", "the tables of the DLLs whose functions have another order"))
            self.write(file, there, self.ours.read(here, end - there), LAID)
        for low, high in self.data.cut:
            self.write(file, low, self.theirs.read(low, high - low), CUT)
        return file

    def write(self, file: bytearray, there: int, data: bytes, source: int) -> None:
        section = self.theirs.section_at(there)
        data = data[:max(0, section.rva + section.stored - there)]                      # .bss is not in the file
        place = there - section.rva + section.raw
        file[place:place + len(data)] = data
        self.sources[place:place + len(data)] = bytes([source]) * len(data)

    def of_part(self, there: int, part: Part) -> bytes:
        if part.here < 0:                               # found by its contents
            return self.theirs.read(there, part.size)
        if part.name not in IMPORTS:
            return bytes(self.turn(part, there, self.fields(part), (self.theirs.base, self.ours.base))[0])
        data = self.ours.read(part.here, part.size)     # RVAs, zeros and numbers of functions
        return bytes(self.turn(part, there, [(at, False) for at in range(0, part.size, 4) if any(data[at:at + 4])
                                             and not data[at + 3] & 0x80], (0, 0))[0])

    def names(self) -> Iterator[tuple[int, str, str]]:
        """(address there, unit, decorated name) of everything of ours that has a name and contents. The unit is the one whose copy LINK
        took."""
        home = {symbol.rva: symbol.object for symbol in reversed(self.beside.images.symbols) if not symbol.static}
        places = [(here, there) for here, there in self.data.moved.items() if here not in self.data.mixed]
        places += [(here, there) for here, found in self.places.items() for there in found]
        labels = self.beside.labels
        for here, there in places:
            part = self.data.parts.get(here) or self.parts.get(here)
            if part is None or self.data.where(self.theirs, there) == ".bss":
                continue
            for label in labels[bisect_left(labels, here):bisect_left(labels, here + part.size)]:
                for scope, name in self.beside.mine.names[label]:
                    yield there + label - here, scope if scope != "-" else home.get(label) or home.get(here) or part.unit, name

    def explain(self) -> list[tuple[str, Finding, int]]:
        """(section, finding, bytes that differ in the file). Each byte counts once, and one that no finding holds is `missing`."""
        size = min(len(self.original), len(self.file))
        wrong = {at for at in range(size) if self.original[at] != self.file[at]} if self.original != self.file else set()
        rows = [("header", finding, self.take(wrong, place, finding.size)) for place, finding in self.header()]
        for finding in sorted(self.findings, key=lambda finding: (finding.size, finding.there)):    # an address before its function
            section = self.theirs.section_at(finding.there) if finding.there else None
            count = self.take(wrong, finding.there - section.rva + section.raw, finding.size) \
                if section and finding.there < section.rva + section.stored else 0
            rows.append((self.data.where(self.theirs, finding.there) if section else finding.text.split()[0], finding, count))
        for place in sorted(wrong):
            if place not in wrong:
                continue
            section = next((section for section in self.theirs.sections if section.raw <= place < section.raw + section.raw_size), None)
            end = place + 1
            while end in wrong:
                end += 1
            rva = place - section.raw + section.rva if section else place
            finding = Finding("missing", rva, end - place, "-", "")
            rows.append((section.name if section else "header", finding, self.take(wrong, place, end - place)))
        return rows

    @staticmethod
    def take(wrong: set[int], place: int, size: int) -> int:
        mine = wrong & set(range(place, place + size))
        wrong -= mine
        return len(mine)

    def header(self) -> Iterator[tuple[int, Finding]]:
        """The fields that differ, with their place in the file."""
        start = struct.unpack_from("<I", self.original, 0x3C)[0]
        optional = start + OPTIONAL
        sections = optional + struct.unpack_from("<H", self.original, start + 20)[0]
        named = {optional + at: name for at, name in LENGTHS.items()}
        named |= {optional + DIRECTORIES + at: f"directory {at // 8}" for at in range(0, sections - optional - DIRECTORIES, 4)}
        named |= {sections + SECTION_HEADER * number + at: f"{section.name} {name}" for number, section in enumerate(self.theirs.sections)
                  for at, name in SECTION_FIELDS.items()}
        for place in range(0, FIRST, 4):
            there, here = (struct.unpack_from("<I", side, place)[0] for side in (self.original, self.file))
            if there != here:
                yield place, Finding("length" if place in named else "header", place, 4, "-",
                                     f"{named.get(place, 'the file')}: {there:#x} there, {here:#x} here")

    # the text

    def lines(self) -> Iterator[str]:
        """The one number comes last."""
        for section, finding, count in sorted(self.rows, key=lambda row: (not row[2], row[0], row[1].there)):
            place = f"{finding.there + (0 if section == 'header' else self.theirs.base):#x}" if finding.there else "-"
            size = "" if count else f" ({finding.size:+} bytes)" if finding.cause == "gap" else f" ({finding.size} bytes)"
            yield f"  {finding.cause:<10}{section:<8}{place:>10}{count or '-':>6} {finding.unit}: {finding.text}{size}"
        for section in self.theirs.sections:
            if section.size != (own := self.ours.section(section.name).size):
                yield f"[link-diff] {section.name} is {own - section.size:+} bytes long"
        if self.open:
            yield (f"[link-diff] {len(self.open)} addresses lead to one of several equal functions, and which one is not decided: "
                   + " ".join(f"{at + self.theirs.base:#x}" for at, _ in self.open[:8]))
        if self.nameless:
            yield (f"[link-diff] {len(self.nameless)} addresses in the contents lead to something without a name in ours: "
                   + " ".join(f"{at + self.theirs.base:#x}" for at in self.nameless[:8]))
        names = ["header", *(section.name for section in self.theirs.sections)]
        ranges = [(0, FIRST), *((section.raw, section.raw + section.raw_size) for section in self.theirs.sections)]
        if sum(high - low for low, high in ranges) != len(self.original) or len(self.original) != len(self.file):
            raise SystemExit(f"[link-diff] the sections do not make up the file: {len(self.original):,} bytes there, "
                             f"{len(self.file):,} here")
        sums = defaultdict(lambda: [0] * len(names))
        for at, (low, high) in enumerate(ranges):
            for source, count in Counter(self.sources[low:high]).items():
                sums[SOURCES[source]][at] += count
        places = defaultdict(lambda: [0] * len(names))
        for section, finding, count in self.rows:
            if count:
                sums[finding.cause + " "][names.index(section)] += count
                places[finding.cause][names.index(section)] += 1
        yield f"{'':<12}" + "".join(f"{name:>12}" for name in names) + f"{'the file':>12}"
        for source in SOURCES.values():
            yield f"{source:<12}" + "".join(f"{count:>12,}" for count in sums[source]) + f"{sum(sums[source]):>12,}"
        yield "of these are wrong, and in so many places:"
        for cause, row in places.items():
            yield f"{cause:<12}" + "".join(f"{f'{count:,} in {found:,}' if count else '-':>12}" for count, found in
                                          zip((*sums[cause + ' '], sum(sums[cause + " "])), (*row, sum(row))))
        wrong, found = sum(sum(sums[cause + " "]) for cause in places), sum(map(sum, places.values()))
        yield f"[link-diff] {wrong:,} bytes in {found:,} places are really wrong"
