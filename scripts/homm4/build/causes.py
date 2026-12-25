"""homm4.build.causes - why a byte of the original is not counted as equal when each thing lies beside the one of its name.

homm4.build.beside counts what is equal by name. Here every other byte of .text, .rdata and .data gets exactly one cause:

    mistake     other bytes, another length, a field that means something else, or something that one side lacks. All are listed
    choice      a field leads to another of several equal functions, because LINK kept another one
    order       a field leads to an adjustor that LINK merged on one side only: the order of the classes is in its checksum. Also
                the bit for an ambiguous base in ??_R3, and padding behind type information that has another neighbour
    name        ours has it in the same place, but the original's thing has no name in our tables: one of the game
    library     the same for a thing of a library. What stands between two things of a library and equals nothing of ours is listed
    alone       it is equal, but nothing leads to it: it stands between two things that lie beside ours

    there    | f | . | g |          `.` stands behind f and in front of g on both sides, and nothing refers to it: the end of a
    here     | f | . | g |          cleanup, a constant that a header brings and nobody uses, padding

Only `mistake` is work on the source, `order` and `choice` are the last step of the link. `name`, `library` and `alone` are no
difference at all, the comparison has only no name there; most of `name` are pointers behind the end of a table. A function that is
not exact takes what belongs to it along: its cleanups, their tables, and the texts that only it uses.

What is equal by name can still stand in another place, and then everything behind it and each pointer to it differ in the file. The
second table counts what is out of order: in .text by the causes of homm4.build.steps, in the data by what it is. Taken out are the
fewest things that leave the rest in the same order on both sides.

Two cleanups of one function with the same code hide a mistake: the function and the table of its states are equal by name, but the
states stand in another order, which is the order of the branches or variables in the source. These functions are listed, too:

    there    state 8 -> 9116b5    state 9 -> 9116ad         here    state 8 -> 9116fd    state 9 -> 911705

What stands only in ours is no byte of the original, so it has a list of its own: an adjustor too many, a constant that a wrong
include brings, the cleanups of a function that is not exact.
"""
from __future__ import annotations

from bisect import bisect_left, bisect_right
from collections import defaultdict
from collections.abc import Iterator
from typing import NamedTuple

from homm4.build import vendor
from homm4.build.beside import DIFFERENT, EQUAL, UNKNOWN, Beside, Piece
from homm4.build.steps import Walk
from homm4.census.link_order import in_order
from homm4.compare.order import THUNK
from homm4.core import tsv
from homm4.delink.targets import FUNCLETS

CAUSES = ("mistake", "choice", "order", "name", "library", "alone")
SECTIONS = (".text", ".rdata", ".data")
PADDING = {0x00, 0x90, 0xCC}
CLASS_BITS = 4                          # the place of the attributes in ??_R3
AMBIGUOUS = 4                           # the bit
NOT_BESIDE = "nothing of ours lies beside it"


class Share(NamedTuple):
    """Bytes of the original with one cause."""
    cause: str
    section: str
    rva: int
    size: int
    text: str


class Hole(NamedTuple):
    """Bytes there that lie beside nothing, and the things in front and behind."""
    section: str
    rva: int
    size: int
    before: Piece | None
    after: Piece | None


class Causes:
    def __init__(self, beside: Beside):
        self.beside, self.theirs, self.ours = beside, beside.theirs, beside.ours
        self.cut = sorted(part for name, parts in vendor.cut_out().items() for part in parts if name in SECTIONS)
        self.cleanups: dict[int, list[tuple[int, int]]] = defaultdict(list)     # function -> (address, size)
        for row in tsv.read(FUNCLETS):
            self.cleanups[int(row["owner"], 16)].append((int(row["rva"], 16), int(row["size"], 16)))
        everything = sorted(beside.pieces())
        symbols = beside.images.symbols
        self.symbols, self.libraries = [symbol.rva for symbol in symbols], [
            symbol.library != "-" or symbol.object == "<common>" and symbol.name.startswith("_") for symbol in symbols]
        self.pieces = [piece for piece in everything if (section := self.theirs.section_at(piece.rva)).name in SECTIONS
                       and piece.rva < section.rva + section.stored and not self.is_cut(piece.rva)]
        self.data = [piece for piece in everything if not self.theirs.in_text(piece.rva)]
        self.wrong = {piece.rva: piece for piece in self.pieces if piece.differs}
        self.shares = [share for piece in self.pieces for share in self.of_piece(piece)]
        # What of ours lies beside something. What is cut out of the original stands in ours, too.
        self.laid = [(piece.here, piece.here + self.end(piece) - piece.rva) for piece in everything]
        holes = list(self.holes())
        owners = self.owners(holes)
        self.shares += (self.of_hole(hole, owners.get(hole.rva)) for hole in holes)

    def is_cut(self, rva: int) -> bool:
        return any(start <= rva < end for start, end in self.cut)

    def end(self, piece: Piece) -> int:
        """The end of what is judged with a piece. The filler behind a function belongs to it, also if its code differs."""
        end = piece.rva + piece.size
        if piece.rva in self.beside.size:
            end += self.beside.filler(end, piece.here + piece.size)
            if piece.differs:
                after = bisect_right(self.beside.starts, piece.rva)
                end = min(-(-end // 16) * 16, self.beside.starts[after])
        section = self.theirs.section_at(piece.rva)
        return min(end, section.rva + section.stored)

    def of_piece(self, piece: Piece) -> Iterator[Share]:
        """What is not equal in a thing that lies beside ours."""
        section, title = self.theirs.section_at(piece.rva).name, self.beside.title(piece.here)
        rest = self.end(piece) - piece.rva - piece.equal - piece.unknown
        if piece.differs:
            yield Share("mistake", section, piece.rva, rest, f"{title}: not exact")
            return
        if piece.unknown:
            nameless = [here for _, here in piece.doubts] if piece.own != UNKNOWN else [piece.here]
            yield Share("library" if all(map(self.in_library, nameless)) else "name", section, piece.rva, piece.unknown,
                        self.beside.title(next((here for here in nameless if not self.in_library(here)), nameless[0])))
        for there, here in piece.wrong:
            rest -= 4
            yield Share(self.of_field(there, here), section, piece.rva, 4,
                        f"{title}: {there + self.theirs.base:#x} for {self.beside.title(here)}")
        if rest:
            cause = "order" if title.startswith("??_R3") and self.other_bit(piece) else "mistake"
            yield Share(cause, section, piece.rva, rest, f"{title}: " + (
                "ambiguous base" if cause == "order" else "another name" if piece.own == DIFFERENT else "other contents"))

    def in_library(self, here: int) -> bool:
        at = bisect_right(self.symbols, here) - 1
        return at >= 0 and self.libraries[at]

    def of_field(self, there: int, here: int) -> str:
        if THUNK.search(self.beside.title(here)):
            return "order"
        size = self.beside.size.get(there)
        return "choice" if size and self.beside.compare(there, here, size)[0] else "mistake"

    def other_bit(self, piece: Piece) -> bool:
        a, b = (image.read(rva, 16) for image, rva in ((self.theirs, piece.rva), (self.ours, piece.here)))
        return a[CLASS_BITS] ^ b[CLASS_BITS] == AMBIGUOUS

    def holes(self) -> Iterator[Hole]:
        for section in (self.theirs.section(name) for name in SECTIONS):
            parts = [(piece.rva, self.end(piece), piece) for piece in self.pieces if self.theirs.section_at(piece.rva) is section]
            parts += [(start, end, None) for start, end in self.cut if start in range(section.rva, section.end)]
            at, before = section.rva, None
            for start, end, piece in sorted(parts, key=lambda part: part[:2]):
                if start > at:
                    yield Hole(section.name, at, start - at, before, piece)
                if end > at:
                    at, before = end, piece
            if at < section.rva + section.stored:
                yield Hole(section.name, at, section.rva + section.stored - at, before, None)

    def owners(self, holes: list[Hole]) -> dict[int, str]:
        """Hole -> the function that is not exact and that alone leads to it, over its cleanups and their tables."""
        starts, found, cleanups = [hole.rva for hole in holes], {}, self.cleanups
        for function, piece in self.wrong.items():
            open_ = [(function, piece.size), *cleanups[function]]
            seen = set()
            while open_:
                start, size = open_.pop()
                for at in range(bisect_right(starts, start) - 1, bisect_left(starts, start + size)):
                    if at >= 0 and start < holes[at].rva + holes[at].size and at not in seen:
                        seen.add(at)
                        found[holes[at].rva] = self.beside.title(piece.here)
                        open_.append((holes[at].rva, holes[at].size))
                sites = self.beside.absolute
                for site in sites[bisect_left(sites, start):bisect_left(sites, start + size)]:
                    target = self.theirs.dword(site) - self.theirs.base
                    at = bisect_right(starts, target) - 1
                    if at >= 0 and target < holes[at].rva + holes[at].size and at not in seen:
                        open_.append((target, 1))
        return found

    def of_hole(self, hole: Hole, owner: str | None) -> Share:
        near = [piece.here + hole.rva - piece.rva for piece in (hole.before, hole.after) if piece]
        verdicts = [self.beside_at(hole, here) for here in near]
        if best := max(verdicts, default=DIFFERENT):
            self.laid.append((near[verdicts.index(best)], near[verdicts.index(best)] + hole.size))
        if best == EQUAL:
            return self.share("alone", hole, "")
        if owner:
            return self.share("mistake", hole, f"belongs to {owner}")
        if best == UNKNOWN:
            return self.share("library" if self.in_library(near[verdicts.index(UNKNOWN)]) else "name", hole, "")
        data = self.theirs.read(hole.rva, hole.size)
        if len(set(data)) == 1 and data[0] in PADDING:
            return self.share("order", hole, "padding")
        if near and all(map(self.in_library, near)):
            return self.share("library", hole, f"{NOT_BESIDE}: {data[:16].hex()}")
        return self.share("mistake", hole, f"{NOT_BESIDE}: {data[:16].hex()}")

    def beside_at(self, hole: Hole, here: int) -> int:
        """The verdict on a hole that is laid beside a place of ours. What it refers to in itself has moved with it."""
        equal, fields = self.beside.compare(hole.rva, here, hole.size)
        if equal != hole.size:
            return DIFFERENT
        return min((self.beside.verdict(*field) for field in fields
                    if field[0] not in range(hole.rva, hole.rva + hole.size) or field[0] - hole.rva != field[1] - here),
                   default=EQUAL)

    @staticmethod
    def share(cause: str, hole: Hole, text: str) -> Share:
        return Share(cause, hole.section, hole.rva, hole.size, text)

    def moved(self) -> dict[tuple[str, str], list[int]]:
        """(section, why or what) -> the sizes of the things that are out of order."""
        found = defaultdict(list)
        for step in Walk(self.beside).steps:
            for part in step.parts:
                if part.there and part.here is None:
                    found[".text", part.cause].append(part.there.span)
        for section in (self.theirs.section(name) for name in SECTIONS[1:]):
            pieces = [piece for piece in self.data if self.theirs.section_at(piece.rva) is section]
            steady = set(in_order([piece.here for piece in pieces]))
            for at, piece in enumerate(pieces):
                if at not in steady:
                    title, stored = self.beside.title(piece.here), piece.rva < section.rva + section.stored
                    found[section.name if stored else ".bss", "type information" if title.startswith("??_R") else
                          "text" if title.startswith("??_C@") else "variable"].append(piece.size)
        return found

    def only_ours(self) -> Iterator[tuple[str, int, int, bool]]:
        """(section, address, size, only padding) of all in ours that lies beside nothing."""
        for section in (self.ours.section(name) for name in SECTIONS):
            at, stop = section.rva, section.rva + section.stored
            for start, end in sorted([row for row in self.laid if row[0] in range(section.rva, stop)] + [(stop, stop)]):
                if start > at:
                    data = self.ours.read(at, start - at)
                    yield section.name, at, start - at, len(set(data)) == 1 and data[0] in PADDING
                at = max(at, end)

    def turned(self) -> Iterator[tuple[int, int]]:
        """The functions that are exact, but whose cleanups stand in another order, and how many of these."""
        for function, cleanups in sorted(self.cleanups.items()):
            places = [self.beside.known[rva] for rva, _ in sorted(cleanups) if rva in self.beside.known]
            if function not in self.wrong and (count := len(places) - len(in_order(places)) if places else 0):
                yield function, count

    def lines(self) -> Iterator[str]:
        """The sums, and everything but what a library or the comparison itself explains."""
        rows = defaultdict(list)
        for share in self.shares:
            rows[share.cause, share.section].append(share.size)
        yield f"{'cause':<10}" + "".join(f"{name:>10}{'places':>8}" for name in SECTIONS)
        for cause in CAUSES:
            yield f"{cause:<10}" + "".join(f"{sum(rows[cause, name]):>10,}{len(rows[cause, name]):>8,}" for name in SECTIONS)
        yield f"{'all':<10}" + "".join(f"{sum(sum(rows[cause, name]) for cause in CAUSES):>10,}"
                                       f"{sum(len(rows[cause, name]) for cause in CAUSES):>8,}" for name in SECTIONS)
        for cause in ("mistake", "choice", "order", "name"):
            yield f"{cause}:"
            for share in sorted(share for share in self.shares if share.cause == cause):
                yield f"  {share.rva + self.theirs.base:#x} {share.size:>6} {share.section:<7} {share.text}"
        yield "library, not shown to be equal:"
        for share in sorted(share for share in self.shares if share.cause == "library" and share.text.startswith(NOT_BESIDE)):
            yield f"  {share.rva + self.theirs.base:#x} {share.size:>6} {share.section:<7} {share.text}"
        yield f"{'out of order':<27}{'things':>8}{'bytes':>10}"
        for (section, what), sizes in sorted(self.moved().items()):
            yield f"  {section:<7} {what:<17}{len(sizes):>8,}{sum(sizes):>10,}"
        rows, padding = list(self.only_ours()), defaultdict(list)
        yield "only in ours:"
        for section, at, size, empty in rows:
            if empty:
                padding[section].append(size)
            else:
                start = self.symbols[bisect_right(self.symbols, at) - 1]
                inside = f" +{at - start:#x}" if at > start else ""
                yield f"  {at + self.ours.base:#x} {size:>6} {section:<7} {self.beside.title(start)}{inside}"
        for section, sizes in padding.items():
            yield f"  padding {sum(sizes):>6} {section:<7} in {len(sizes)} places"
        yield "cleanups of an exact function in another order:"
        for function, count in self.turned():
            yield f"  {function + self.theirs.base:#x} {count:>6} {self.beside.title(self.beside.place.get(function, 0))}"
