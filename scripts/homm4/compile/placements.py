"""homm4.compile.placements - where the pieces of our objects stand in an image that has no map.

    homm4 --image KEY placements [--write]       --> config/retail/KEY/placements.tsv

A source that the game compiles too keeps the game's `VA` lines; this table says where the image has the same things. It follows
from the image's census and from our objects alone, compiled with the image's flags, so a change of a source changes it. It is
LINK's work done backwards. A piece is a section of an object; a section of data that is not COMDAT is cut at its names, because
the compiler orders the variables of a unit by its state.

    body       the section of a function of ours has, outside of its relocated fields, the bytes of exactly one function of the
               census. A function that only its unit can define is looked for in the unit's stretch alone; an inline function
               or a copy of a template, which LINK takes from any object, in the whole program. Where several ordinary
               functions of a unit have those bytes, their references can tell them apart
    table      the initializers of a unit stand in the image's table (.CRT$XCU, at the start of .data) in the order of its object,
               and those of its own statics come first: the entries that point into the unit, when each points to a function of
               the size of ours
    claim      a function of the image's own sources stands where its VA line or the image's names.tsv says
    name       the image's table of imported names (config/symbols/KEY/functions.tsv) has the function's name at an address
               where a copy of ours has the image's bytes: one voice, as if a field named it
    referent   a field of a placed piece refers to a name or to another piece of the object: the image's bytes in the field give
               the address. Only a piece whose other bytes the image has there is asked, so a function that differs gets its place
               from those that call it and gives none, except that a claimed function of the right size speaks by its calls
               when what it calls has the image's bytes there. Two functions that differ in a field alone can stand for each
               other, so every field has one voice and a place needs more voices than any other place

    rva  size  kind      name  unit                          evidence
               function        `-`, or the unit of a static
               data

A name that would have two addresses has none, and what the source claims itself has no row. Nothing here is a score.
Where not every unit of the image is compiled, `--write` lays its rows over the table and removes none: the whole table is
written where all objects are.
"""
from __future__ import annotations

import argparse
import re
from bisect import bisect_right
from collections import Counter, defaultdict
from typing import NamedTuple

from homm4.compile import cc
from homm4.core import coff, image, tables, tsv
from homm4.core.exact_link import plain
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources

TABLE = tables.RETAIL / "placements.tsv"
#: The same columns without `evidence`, kept by hand: a function of a shared source that only the image has, or that it compiled
#: from another text, so that its body is not found. Its rows go before those of TABLE.
BY_HAND = tables.RETAIL / "placements-by-hand.tsv"
#: Fewer bytes than this outside of the fields are alike by chance.
ENOUGH = 8
#: Names that the compiler numbers anew with every change, other than the initializers: no row.
NUMBERED = re.compile(r"_?\$(?:[STL]|SG)\d+$|__(?:ehhandler|unwindfunclet|catch|ehfuncinfo|unwindtable|tryblocktable)\$")
#: A deleting destructor, and what only one for arrays has: test bl, 2.
DELETING = re.compile(r"\?\?_E.*@@[A-Z]AEPAXI@Z$")
ARRAYS = re.compile(rb"\xf6(?:[\xc0-\xc7]|\x44\x24.)\x02", re.S)
#: How LINK chooses among COMDAT sections of one name: any of them, the mark of an inline function and of a template's copy.
ANY = 2
#: The voices of a piece that was found by its body or in the table, and the rounds after which the voices have to agree.
SEED, ROUNDS = 1000, 200
#: The round from which a place that still changes is taken for one that never settles. A first place is no change: in
#: editor_artifact each function that fills the table names the next, and the last of them is found many rounds later.
SETTLED = 12

Key = tuple[str, int, int]                      # unit, number of the section, where the piece begins in it


class Field(NamedTuple):
    offset: int
    kind: int
    addend: int
    target: str | Key                           # a public name, or a piece of the same object
    delta: int                                  # of the symbol behind the start of that piece


class Piece(NamedTuple):
    section: str
    code: bool
    data: bytes                                 # without the filling that the compiler puts behind a function
    fields: tuple[Field, ...]
    names: tuple[tuple[str, str, int], ...]     # scope, name, offset


def destructor(name: str, code: bytes) -> str:
    """`??_E`, the deleting destructor for arrays, is mostly a second name of `??_G`, the one for
    a single object. The debug map lists both, and homm4-symbols may keep either."""
    return "??_G" + name[4:] if DELETING.match(name) and not ARRAYS.search(code) else name


def pieces(unit: str, object_: coff.Coff) -> dict[Key, Piece]:
    cuts: dict[int, list[int]] = {}
    for number, section in enumerate(object_.sections, 1):
        if not section.code and not section.once:
            cuts[number] = sorted({0} | {symbol.value for symbol in object_.symbols if symbol.section == number
                                         and symbol.storage in (coff.EXTERNAL, coff.STATIC)})

    def home(number: int, offset: int) -> int:
        starts = cuts.get(number, [0])
        return starts[max(0, bisect_right(starts, offset) - 1)]

    found: dict[Key, Piece] = {}
    named: dict[tuple[int, int], list[tuple[str, str, int]]] = defaultdict(list)
    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.storage in (coff.EXTERNAL, coff.STATIC):
            if symbol.name != object_.sections[symbol.section - 1].name and not NUMBERED.match(symbol.name):
                start = home(symbol.section, symbol.value)
                named[symbol.section, start].append(("-" if symbol.storage == coff.EXTERNAL else unit, plain(symbol.name),
                                                     symbol.value - start))
    for number, section in enumerate(object_.sections, 1):
        if section.name.startswith((".debug", ".drectve")):
            continue
        starts = cuts.get(number, [0])
        fields: dict[int, list[Field]] = defaultdict(list)
        for fixup in section.relocations:
            if fixup.kind not in (coff.REL32, coff.DIR32) or fixup.symbol.section < 0 or not section.data:
                continue
            start, symbol = home(number, fixup.offset), fixup.symbol
            addend = int.from_bytes(section.data[fixup.offset:fixup.offset + 4], "little", signed=True)
            if symbol.section == 0 or symbol.storage == coff.EXTERNAL:
                target, delta = plain(symbol.name), 0
            else:
                # A section's own name stands for its first byte: the field's number says which piece is meant.
                whole = symbol.name == object_.sections[symbol.section - 1].name
                there = home(symbol.section, symbol.value + (addend if whole else 0))
                target, delta = (unit, symbol.section, there), symbol.value - there
            fields[start].append(Field(fixup.offset - start, fixup.kind, addend, target, delta))
        for start, end in zip(starts, [*starts[1:], section.size]):
            data = section.data[start:end]
            if section.code:
                last = max((field.offset + 4 for field in fields[start]), default=0)
                data = data[:max(len(data.rstrip(b"\x90\xcc")), last)]
            found[unit, number, start] = Piece(section.name, section.code, data, tuple(sorted(fields[start])),
                                               tuple(named[number, start]))
    return found


class Placer:
    def __init__(self, view: Pe, units: list[str]):
        self.view = view
        self.census = {function.rva: function for function in tables.functions()}
        self.objects = {unit: coff.Coff.read(cc.BASE / f"{unit}.obj") for unit in units}
        self.pieces: dict[Key, Piece] = {}
        for unit, object_ in self.objects.items():
            self.pieces |= pieces(unit, object_)
        self.defined: dict[str, list[tuple[Key, int]]] = defaultdict(list)      # public name -> piece, offset
        for key, piece in self.pieces.items():
            for scope, name, offset in piece.names:
                if scope == "-":
                    self.defined[name].append((key, offset))
        # A deleting destructor is called as ??_E, which its object has as a weak name of its ??_G: the calls speak for that one.
        for object_ in self.objects.values():
            for symbol in object_.symbols:
                if symbol.storage == coff.WEAK and symbol.name.startswith("??_E") and plain(symbol.name) not in self.defined:
                    self.defined[plain(symbol.name)] = self.defined.get(plain("??_G" + symbol.name[4:]), [])
        self.seeds: dict[Key, tuple[int, str]] = {}         # piece -> rva, body or table
        self.places: dict[Key, int] = {}
        self.names: dict[str, int] = {}
        self.hints = {plain(name.name): rva for rva, name in tables.names().items()
                      if rva in self.census and any(self.fits(self.pieces[key], rva - offset) is not None
                                                    for key, offset in self.defined.get(plain(name.name), ()))}
        self.alone: set[str] = set()                        # names that only the table of names places
        self.split = 0                                      # names whose voices did not agree
        self.asked: dict[tuple[Key, int], list[tuple[str | Key, int]] | None] = {}

    def fits(self, piece: Piece, rva: int) -> bytes | None:
        """The image's bytes there, if they are the piece's outside of its fields."""
        home = self.view.section_at(rva)
        if home is None or rva + len(piece.data) > home.rva + home.stored:
            return None
        theirs, at = self.view.read(rva, len(piece.data)), 0
        for field in piece.fields:
            if theirs[at:field.offset] != piece.data[at:field.offset]:
                return None
            at = field.offset + 4
        return theirs if theirs[at:] == piece.data[at:] else None

    def bodies(self) -> None:
        """Step `body`."""
        first: dict[bytes, list[int]] = defaultdict(list)
        for rva, function in self.census.items():       # by the bytes in front of any field
            first[self.view.read(rva, min(4, function.size))].append(rva)
        units = tables.link_order()
        begins = [unit.start for unit in units]
        entries = {(unit, symbol.section) for unit, object_ in self.objects.items() for symbol in object_.symbols
                   if symbol.type == coff.FUNCTION_TYPE and symbol.value == 0}
        # The section's own symbol says how LINK chooses among several of its name: 2, any of them.
        shared = {(unit, symbol.section) for unit, object_ in self.objects.items() for symbol in object_.symbols
                  if symbol.section > 0 and symbol.name == object_.sections[symbol.section - 1].name and len(symbol.aux) > 14
                  and symbol.aux[14] == ANY}
        ordinary: dict[str, dict[int, list[Key]]] = defaultdict(lambda: defaultdict(list))
        for key, piece in self.pieces.items():
            if piece.section != ".text" or key[:2] not in entries or len(piece.data) - 4 * len(piece.fields) < ENOUGH:
                continue
            head = min([field.offset for field in piece.fields] + [4])
            near = first[piece.data[:4]] if head >= 4 else self.census
            found = [rva for rva in near if 0 <= self.census[rva].size - len(piece.data) < 4 and self.fits(piece, rva)]
            if key[:2] not in shared:
                found = [rva for rva in found if units[bisect_right(begins, rva) - 1].unit == key[0]]
            if len(found) == 1:
                self.seeds[key] = (found[0], "body")
                if key[:2] not in shared:
                    ordinary[key[0]][found[0]].append(key)
        for groups in ordinary.values():
            if any(len(keys) > 1 for keys in groups.values()):
                self.distinguish(groups)

    def distinguish(self, groups: dict[int, list[Key]]) -> None:
        """Tell apart ordinary functions of one unit that agree outside their fields.

        For example, several accessors can read different members of one table with the same instructions.
        Take the table's address from unambiguous bodies alone. Two copies of the same function can still
        share an address, and where nothing agrees we leave the decision to the other evidence.
        """
        known: dict[str | Key, set[int]] = defaultdict(set)
        for rva, keys in groups.items():
            if len(keys) == 1:
                for target, address in self.ask(keys[0], rva):
                    known[target].add(address)

        def agrees(key: Key, rva: int) -> bool:
            seen: dict[str | Key, int] = {}
            for target, address in self.ask(key, rva):
                if seen.setdefault(target, address) != address:
                    return False
                if len(known[target]) == 1 and address not in known[target]:
                    return False
                if not isinstance(target, str):
                    table = self.pieces[target]
                    if (table.section == ".rdata" and not table.fields and len(table.data) >= ENOUGH
                            and self.fits(table, address) is None):
                        return False
            return True

        for rva, keys in groups.items():
            if len(keys) > 1:
                rejected = [key for key in keys if not agrees(key, rva)]
                if len(rejected) < len(keys):
                    for key in rejected:
                        del self.seeds[key]

    def claims(self) -> None:
        """Step `claim`."""
        said: dict[tuple[str, str], int] = {(unit, plain(name)): rva for rva, kind, unit, name in tables.by_hand()
                                            if kind == "function"}
        for unit in self.objects:
            record = ROOT / image.path("build/gen/claims") / f"{unit}.tsv"
            for row in tsv.read(record) if record.is_file() else ():
                if row["rva"] != "-" and row["kind"] == "function" and row["file"] != "-" and image.own(ROOT / row["file"]):
                    said[unit, plain(row["name"])] = int(row["rva"], 16)
        for key, piece in self.pieces.items():
            for scope, name, offset in piece.names:
                rva = said.get((key[0], name), said.get(("-", name)) if scope == "-" else None)
                if rva is not None and piece.code:
                    self.seeds[key] = (rva - offset, "claim")

    def tables(self) -> None:
        """Step `table`."""
        at = self.view.section(".data").rva
        while self.view.dword(at) == 0:
            at += 4
        slots = []                                          # where the entry stands, the function that it names
        while value := self.view.dword(at):
            slots.append((at, value - self.view.base))
            at += 4
        order = tables.link_order()
        ends = dict(zip((unit.unit for unit in order), ((unit.start, after.start) for unit, after in zip(order, order[1:]))))
        for unit, object_ in self.objects.items():
            if unit not in ends:
                continue
            start, end = ends[unit]
            mine = [(slot, rva) for slot, rva in slots if start <= rva < end]
            for number, section in enumerate(object_.sections, 1):
                if section.name != ".CRT$XCU" or section.once or not mine:
                    continue
                # One piece for each entry, because each has a name: _$S22 = &_$E23.
                entries = [self.pieces.get((unit, number, 4 * index)) for index in range(len(section.data) // 4)]
                if len(mine) < len(entries) or any(entry is None or len(entry.fields) != 1 for entry in entries):
                    continue
                if any(slot != mine[0][0] + 4 * index for index, (slot, _) in enumerate(mine[:len(entries)])):
                    continue
                sizes = [len(self.pieces[entry.fields[0].target].data) if not isinstance(entry.fields[0].target, str) else -1
                         for entry in entries]
                if all(rva in self.census and 0 <= self.census[rva].size - size < 4 for (_, rva), size in zip(mine, sizes)):
                    for index in range(len(entries)):
                        self.seeds[unit, number, 4 * index] = (mine[index][0], "table")

    def ask(self, key: Key, rva: int) -> list[tuple[str | Key, int]]:
        """What the fields of a piece say when it stands at `rva`: (name or piece, its address)."""
        if (key, rva) not in self.asked:
            piece, said = self.pieces[key], []
            theirs = self.fits(piece, rva) if piece.fields else None
            for field in piece.fields if theirs is not None else ():
                value = int.from_bytes(theirs[field.offset:field.offset + 4], "little", signed=field.kind == coff.REL32)
                if field.kind == coff.REL32:
                    target = rva + field.offset + 4 + value - field.addend
                else:
                    target = value - self.view.base - field.addend
                if self.view.section_at(target) is not None:
                    said.append((field.target, target - field.delta))
            if theirs is None and self.seeds.get(key, (0, ""))[1] == "claim":
                said = self.calls(piece, rva)
            self.asked[key, rva] = said
        return self.asked[key, rva]

    def calls(self, piece: Piece, rva: int) -> list[tuple[str | Key, int]]:
        """What the calls of a function say that the source claims and that differs, by a register for example: where the image has
        a call at the same byte, and the function of ours that ours calls has the image's bytes at its target."""
        said: list[tuple[str | Key, int]] = []
        if rva not in self.census or not 0 <= self.census[rva].size - len(piece.data) < 4:
            return said
        theirs = self.view.read(rva, len(piece.data))
        for field in piece.fields:
            at = field.offset
            if field.kind != coff.REL32 or not theirs[at - 1:at] == piece.data[at - 1:at] == b"\xe8":
                continue
            target = rva + at + 4 + int.from_bytes(theirs[at:at + 4], "little", signed=True) - field.addend
            ours = [(field.target, 0)] if not isinstance(field.target, str) else self.defined.get(field.target, ())
            if target in self.census and any(self.fits(self.pieces[key], target - offset) is not None for key, offset in ours):
                said.append((field.target, target - field.delta))
        return said

    def referents(self) -> None:
        """Step `referent`: the voices are counted anew until the places stay."""
        def chosen(voices: Counter) -> int | None:
            (rva, most), *others = voices.most_common(2)
            return None if others and others[0][1] == most else rva

        places = {key: rva for key, (rva, _) in self.seeds.items()}
        names: dict[str, int] = {}
        swinging: set[str | Key] = set()                    # what goes to and fro between two places gets none
        for count in range(ROUNDS):
            for_piece: dict[Key, Counter] = defaultdict(Counter)
            for_name: dict[str, Counter] = defaultdict(Counter)
            for key, (rva, _) in self.seeds.items():
                for_piece[key][rva] += SEED
            for name, rva in self.hints.items():
                for_name[name][rva] += 1
            for key, rva in places.items():
                for target, address in self.ask(key, rva):
                    (for_name if isinstance(target, str) else for_piece)[target][address] += 1
            new_names = {name: rva for name, voices in for_name.items() if (rva := chosen(voices)) is not None}
            self.split = len(for_name) - len(new_names) + len(swinging)
            for name, rva in new_names.items():
                for key, offset in self.defined.get(name, ()):
                    for_piece[key][rva - offset] += for_name[name][rva]
            new_places = {key: rva for key, voices in for_piece.items()
                          if key not in swinging and (rva := chosen(voices)) is not None}
            new_names = {name: rva for name, rva in new_names.items() if name not in swinging}
            if (new_places, new_names) == (places, names):
                break
            if count >= SETTLED:
                for old, new in ((places, new_places), (names, new_names)):
                    swinging |= {key for key, rva in old.items() if new.get(key) != rva}
            places, names = new_places, new_names
        else:
            raise SystemExit(f"[placements] the places still move after {ROUNDS} rounds")
        self.places, self.names = places, names
        self.alone = {name for name, rva in self.hints.items() if names.get(name) == rva and for_name[name][rva] == 1}

    def usual(self, rva: int, name: str) -> str:
        return destructor(name, self.view.read(rva, self.census[rva].size)) if rva in self.census else name

    def rows(self) -> list[tuple[int, int, str, str, str, str]]:
        """Every name with one address: those of the placed pieces, and those that our objects only refer to."""
        where: dict[tuple[str, str], set[int]] = defaultdict(set)
        code: set[tuple[str, str]] = set()
        equal: set[tuple[str, str]] = set()             # functions of which a copy of ours has the image's bytes
        seeded: dict[tuple[str, str], str] = {}
        for key, rva in self.places.items():
            piece = self.pieces[key]
            for scope, name, offset in piece.names:
                where[scope, name].add(rva + offset)
                if piece.code:
                    code.add((scope, name))
                    if self.fits(piece, rva) is not None:
                        equal.add((scope, name))
                if key in self.seeds:
                    seeded[scope, name] = self.seeds[key][1]
        for name, rva in self.names.items():
            if not NUMBERED.match(name):
                where["-", name].add(rva)
        # Where one of our functions has the image's bytes, another of ours that differs is not that function: its callers in
        # the image call the first. So the second has no address, and those callers show the difference.
        taken = {next(iter(addresses)) for key, addresses in where.items() if key in equal and len(addresses) == 1}
        found = []
        for (scope, name), addresses in where.items():
            if len(addresses) != 1 or ((scope, name) in code and not addresses <= self.census.keys()):
                continue
            rva, = addresses
            if (scope, name) in code and (scope, name) not in equal and rva in taken:
                continue
            if seeded.get((scope, name)) == "claim":
                continue
            kind = "function" if rva in self.census else "data"
            if name != (usual := self.usual(rva, name)):    # a table of virtual functions names the one for arrays
                if (scope, usual) in where:
                    continue
                name = usual
            found.append((rva, self.census[rva].size if kind == "function" else 0, kind, name, scope,
                          seeded.get((scope, name), "name" if scope == "-" and name in self.alone else "referent")))
        return sorted(found)


def place(units: list[str]) -> Placer:
    placer = Placer(Pe(VIEW), units)
    placer.bodies()
    placer.tables()
    placer.claims()
    placer.referents()
    return placer


def read() -> dict[tuple[str, str], tuple[int, int, str]]:
    """(unit of a static or `-`, name) -> rva, size, kind; nothing for the game, whose sources say it themselves."""
    if image.IS_GAME:
        return {}
    return {(row["unit"], row["name"]): (int(row["rva"], 16), int(row["size"], 16), row["kind"])
            for row in [*tables.rows(TABLE), *tables.rows(BY_HAND)]}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 placements", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write", action="store_true", help="replace the table")
    mode.add_argument("--check", action="store_true", help="require every unit and compare the table without writing")
    args = parser.parse_args(argv)
    if image.IS_GAME:
        raise SystemExit("[placements] the game's sources name their addresses themselves: use --image KEY")
    units = [unit for unit in sources() if (cc.BASE / f"{unit}.obj").is_file()]
    if args.check and len(units) != len(sources()):
        raise SystemExit(f"[placements] missing objects: run `homm4 --image {image.KEY} build` first")
    placer = place(units)
    rows = placer.rows()
    functions = [row for row in rows if row[2] == "function"]
    seeds = Counter(how for _, how in placer.seeds.values())
    print(f"[placements] {len(units)} of {len(sources())} units are compiled; {seeds['body']:,} of their functions have "
          f"the image's bytes at one place, {seeds['table']:,} initializers stand in its table")
    print(f"[placements] {len(functions):,} names of {len({row[0] for row in functions}):,} functions and "
          f"{len(rows) - len(functions):,} of data have a place; the voices for {placer.split:,} names did not agree")
    if args.write and len(units) < len(sources()):
        # A checkout with a few objects knows less than the table: its rows are laid over those that are there.
        fresh = {(row[4], row[3]): row for row in rows}
        rest = [(int(row["rva"], 16), int(row["size"], 16), row["kind"], placer.usual(int(row["rva"], 16), row["name"]),
                 row["unit"], row["evidence"]) for row in tables.rows(TABLE)]
        kept = list({(row[4], row[3]): row for row in rest if (row[4], row[3]) not in fresh}.values())
        print(f"[placements] not every unit is compiled here: {len(kept):,} rows of the table stay, {len(rows):,} are laid over it")
        rows = sorted([*kept, *rows])
    header = ["rva", "size", "kind", "name", "unit", "evidence"]
    rendered = [(f"{rva:#x}", f"{size:#x}", kind, name, unit, evidence) for rva, size, kind, name, unit, evidence in rows]
    if args.write:
        tsv.write(TABLE, header, rendered,
                  f"Written by `homm4 --image {image.KEY} placements --write` from our objects and the census. Do not edit.")
    elif args.check and rendered != [tuple(row[key] for key in header) for row in tables.rows(TABLE)]:
        raise SystemExit(f"[placements] {TABLE.relative_to(ROOT)} is stale. "
                         f"Run `homm4 --image {image.KEY} build --write-placements` to refresh it.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
