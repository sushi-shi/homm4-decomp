"""homm4 sizes - the sizes of the classes that the executable proves, against our source.

    homm4 sizes                 compare; prints every difference and what the executable has and we lack
    homm4 sizes CLASS...        all proofs for these classes
    homm4 sizes --write         write config/retail/class-sizes.tsv
    homm4 sizes --mark PATH...  write the sizes of the table at the end of the classes in these files or folders, as in include/game

    the executable: type information, code of the exact functions --+
    our objects: which constructor stands in a call ----------------+--> proofs --> class-sizes.tsv
    our classes as clang lays them out (the scan of `homm4 debt`) --+--> differences

    proof       what it is
    new         `new` asks for so many bytes, and a constructor or the virtual table of the class follows
    throw       the record of `throw` has the size
    array       the compiler's helper for arrays gets the size of an element with its constructor or destructor
    vector      a function of vector<class> divides or multiplies by it
    list        a node of list<class> is 8 bytes longer
    base        the next base of a derived class begins behind it, in the type information
    place       an exact member function touches what our source has directly behind a member or base of the class
    derived     `new` asks for so many bytes for a derived class that adds nothing in our source, as the final classes of the scripts

In an exact function our class has the same size as theirs, or its code would differ. So a difference comes from what is not such code:
type information, or a function that has a wrong name. Therefore every name that our tables give to a function of vector<class> has to
fit the number by which its code divides, whether we have the code or not. `named by` says who names the class: `types`, the type
information of the executable, or `function`, a name of the debug map or of ours. The last three proofs are weak, they show only how
large the class can be: behind a base or member there can be room, and a derived class can have members. So they count only where our
source agrees, and cannot show what the size is instead. One that is too small for our class is a difference.

The mark is a comment, `}; // SIZE(t_army, 0x180)`. homm3-decomp has a macro of this name that clang checks. Here a macro is out of the
question: the line that defines it, in one header and with nothing behind it, changes the order in which Visual C++ writes type
information and inline functions (9 of 12 units). Comments change nothing in the same units. So this command checks the marks: it names
the files whose marks are not those of the table. `--mark` can be repeated: it writes those that are missing, corrects those with
another number and takes away those without a row.
"""
from __future__ import annotations

import argparse
import json
import re
from collections import defaultdict
from collections.abc import Iterator
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.census import memory, rtti
from homm4.cleanliness import scan
from homm4.compile.cc import BASE
from homm4.core import coff, decorated, tables, tsv
from homm4.core.decorated import Class
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT

TABLE = tables.RETAIL / "class-sizes.tsv"
HEADER = ["class", "source", "size", "proof", "named_by", "address", "places"]
BANNER = """\
Written by `homm4 sizes --write`; do not edit. The sizes of the classes that the executable proves.
source    the file, for a class in a namespace without a name, which is `-` in the class
proof     see `homm4 sizes --help`; address: the instruction or the record; places: how many there are of this kind
named_by  types: the type information of the executable; function: the name of a function"""
#: From the strongest to the weakest.
KINDS = ("new", "throw", "array", "vector", "list", "base", "place", "derived")
#: What stands around the value in a node of std::list.
LINKS = 8
JOBS = 6
NEW = "??2@YAPAXI@Z"
HELPERS = ("??_H@", "??_L@", "??_M@")
#: Of a member function: an instruction that is the first to touch this offset of `this`.
Touched = tuple[str, int, int]


class Proof(NamedTuple):
    class_: Class
    size: int
    kind: str
    named: str
    at: int


class Ours(NamedTuple):
    """A class of our source."""
    name: str
    file: str
    line: int
    end: int
    size: int
    places: list[tuple[int, str, str]]


# the executable -------------------------------------------------------------------------------------------------------


@cache
def image() -> Pe:
    return Pe(VIEW)


@cache
def types() -> rtti.Types:
    return rtti.Types(image())


@cache
def names() -> list[tuple[int, str, str]]:
    """(RVA, unit of a static or `-`, name), the kept name of a folded function first."""
    rows = [row for row in tsv.read(model.OUTPUT) if row["kind"] != "data"]
    return [(int(row["rva"], 16), row["scope"], model.plain(row["name"])) for row in sorted(rows, key=lambda row: row["kind"] == "fold")]


@cache
def reader() -> memory.Reader:
    found = {name: rva for rva, _, name in names() if name == NEW or name.startswith(HELPERS)}
    return memory.Reader(image(), found.pop(NEW), set(found.values()), {rva for rva, _, name in names() if name.startswith("??0")},
                         set(types().tables))


class Unit:
    """The functions of our object that have the code of the executable, and the names that it gives to them and to what they refer
    to. LINK keeps one of several equal functions, so the executable has a call of `~t_key` where our object names the class."""

    def __init__(self, unit: str):
        self.object = coff.Coff.read(BASE / f"{unit}.obj")
        self.fields = [{fixup.offset: fixup.symbol.name for fixup in section.relocations} for section in self.object.sections]
        addresses: dict[str, int] = {}
        for rva, scope, name in names():
            if scope == unit:
                addresses[name] = rva
            elif scope == "-":
                addresses.setdefault(name, rva)
        self.symbols = defaultdict(list)
        for symbol in self.object.symbols:
            if symbol.type == coff.FUNCTION_TYPE and symbol.section > 0 and (rva := addresses.get(model.plain(symbol.name))) is not None:
                if self.equal(symbol, rva):
                    self.symbols[rva].append(symbol)

    def equal(self, symbol: coff.Symbol, rva: int) -> bool:
        """The same instructions; what they refer to is not compared."""
        theirs = bytearray(image().read(rva, reader().functions[rva].code))
        ours = bytearray(self.object.sections[symbol.section - 1].data[symbol.value:symbol.value + len(theirs)])
        for offset in self.fields[symbol.section - 1]:
            if 0 <= (at := offset - symbol.value) <= len(theirs) - 4:
                ours[at:at + 4] = theirs[at:at + 4]
        return ours == theirs

    def names(self, rva: int) -> list[str]:
        return [symbol.name for symbol in self.symbols[rva]]

    def target(self, rva: int, at: int) -> str | None:
        """What the instruction `at` of the function refers to."""
        for symbol in self.symbols[rva]:
            fields = self.fields[symbol.section - 1]
            for offset in range(symbol.value + at - rva + 1, symbol.value + at - rva + 12):
                if offset in fields:
                    return fields[offset]
        return None


def holds(outer: str, inner: str) -> bool:
    """The class or a base of it."""
    return outer == inner or any(base.class_ == inner for base in types().bases.get(outer, ()))


def owner(made: memory.Made, unit: Unit, rva: int) -> tuple[Class, str] | None:
    """The class of a new object: of all whose constructor or table shows up at its beginning, the one that holds the others."""
    found: dict[str, str] = {}
    for mark in made.marks:
        if mark.call and mark.offset == 0:
            called = decorated.member_of(unit.target(rva, mark.at) or "")
            if called:
                found.setdefault(called[0].text, "function")
        elif not mark.call and types().tables[mark.target].offset == mark.offset:
            found[types().tables[mark.target].class_] = "types"
    top = [name for name in found if all(holds(name, other) for other in found)]
    try:
        return (decorated.class_at(top[0]), found[top[0]]) if len(top) == 1 else None
    except decorated.Unread:
        return None


def bases_of(class_: Class) -> Iterator[Class]:
    """The bases whose name can be read."""
    for base in types().bases.get(class_.text, ()):
        try:
            yield decorated.class_at(base.class_)
        except decorated.Unread:
            pass


def container(name: str) -> tuple[str, Class] | None:
    """`vector` or `list` and the class of its elements, for a member function of it."""
    member = decorated.member_of(name)
    match = re.match(r"\?\$(vector|list)@", member[0].text) if member else None
    element = decorated.element(member[0]) if match else None
    return (match[1], element) if element else None


def of_function(rva: int, unit: Unit) -> Iterator[Proof]:
    found = reader().read(rva)
    own = unit.names(rva)
    boxes = {box for name in own if (box := container(name))}
    vectors, lists = ([element for kind, element in boxes if kind == wanted] for wanted in ("vector", "list"))
    for made in found.made[1:]:
        size = made.size
        if isinstance(size, memory.Number) and (whose := owner(made, unit, rva)):
            yield Proof(whose[0], size.value, "new", whose[1], made.at)
            yield from (Proof(base, size.value, "derived", whose[1], made.at) for base in bases_of(whose[0]))
        elif isinstance(size, memory.Number) and any("_Buynode@" in name for name in own):
            yield from (Proof(element, size.value - LINKS, "list", "function", made.at) for element in lists)
        elif isinstance(size, memory.Count) and size.factor > 1:
            yield from (Proof(element, size.factor, "vector", "function", made.at) for element in vectors)
    for array in found.arrays:
        if called := decorated.member_of(unit.target(rva, array.site) or ""):
            yield Proof(called[0], array.size, "array", "function", array.at)
    if len({division.by for division in found.divisions}) == 1:
        yield from (Proof(element, found.divisions[0].by, "vector", "function", found.divisions[0].at) for element in vectors)


def touched(rva: int, unit: Unit) -> Iterator[Touched]:
    members = {member[0].text for name in unit.names(rva) if (member := decorated.member_of(name))}
    if members:
        for offset, at in reader().read(rva).touched.items():
            yield from ((class_, offset, at) for class_ in members)


def of_names(unit: str) -> Iterator[tuple[int, str, Proof]]:
    """What the names of our tables say about the functions of vectors in the unit, folded ones too."""
    for rva, _, name in names():
        if rva in reader().functions and tables.unit_of(rva) == unit and (box := container(name)) and box[0] == "vector":
            divisions = reader().read(rva).divisions
            if len({division.by for division in divisions}) == 1:
                yield rva, name, Proof(box[1], divisions[0].by, "vector", "function", divisions[0].at)


def of_unit(name: str) -> tuple[list[Proof], list[Touched], int, list[tuple[int, str, Proof]]]:
    unit, proofs, places, count = Unit(name), [], [], 0
    for rva in unit.symbols:
        if tables.unit_of(rva) == name:         # an inline function counts once, where the executable has it
            proofs += of_function(rva, unit)
            places += touched(rva, unit)
            count += 1
    return proofs, places, count, [*of_names(name)]


def of_types() -> Iterator[Proof]:
    for rva, class_, size in types().thrown():
        yield Proof(decorated.class_at(class_), size, "throw", "types", rva)


def of_bases() -> Iterator[Proof]:
    """A base ends where the next one begins, or a little in front of it. One with a virtual base is shorter there than alone."""
    tables_ = {table.class_: rva for rva, table in types().tables.items() if table.offset == 0}
    for class_, all_ in types().bases.items():
        direct = types().direct(class_)
        plain = sorted((base.offset, base.class_) for base in direct if not base.virtual
                       and not any(inner.virtual for inner in all_[all_.index(base) + 1:all_.index(base) + 1 + base.inside]))
        starts = sorted(base.offset for base in direct if not base.virtual)
        for offset, base in plain:
            if (behind := next((start for start in starts if start > offset), None)) is not None:
                try:
                    yield Proof(decorated.class_at(base), behind - offset, "base", "types", tables_.get(class_, 0))
                except decorated.Unread:
                    pass


def gather() -> tuple[list[Proof], dict[str, dict[int, int]], list[tuple[int, str, Proof]]]:
    """All proofs but `place`; what the exact member functions touch, class -> offset -> instruction; what the names say."""
    proofs, places, count, named = [*of_types(), *of_bases()], defaultdict(dict), 0, []
    reader()                            # read once, and not by every process
    with ProcessPoolExecutor(JOBS) as pool:
        for found, touched_, exact, named_ in pool.map(of_unit, tables.game_units(), chunksize=4):
            proofs += found
            named += named_
            count += exact
            for class_, offset, at in touched_:
                places[class_].setdefault(offset, at)
    print(f"[sizes] {count:,} of {len(reader().functions):,} functions have the code of our objects")
    return proofs, places, named


# our source -----------------------------------------------------------------------------------------------------------


@cache
def classes() -> dict[tuple[str, str], Ours]:
    """(name, source of a namespace without a name or `-`) -> class."""
    _, records, _ = scan.gather(list(scan.units()))
    found = {}
    for name, value, file, line in records["size"]:
        if "<" in name:                 # `template class t_actor_model<...>;`: a template has no size of its own
            continue
        size, end, places = json.loads(value)
        source = Path(file).name.lower() if "-" in name.split("::") else "-"
        found[name, source] = Ours(name, file, line, end, size, [tuple(place) for place in places])
    return found


def key(class_: Class) -> tuple[str, str]:
    return class_.name, class_.source


def of_places(places: dict[str, dict[int, int]]) -> Iterator[Proof]:
    """`t_town m_town; int m_count;`: a member function that touches m_count shows where m_town ends."""
    for text, touched_ in places.items():
        class_ = decorated.class_at(text)
        if (outer := classes().get(key(class_))) is None:
            continue
        for (offset, type_, _), (behind, _, _) in zip(outer.places, outer.places[1:]):
            match = re.fullmatch(r"(.+?)(?:\[(\d+)\])?", type_)
            name = match[1].replace("(anonymous namespace)", "-").replace("<unnamed>", "-")
            inner = classes().get((name, class_.source)) or classes().get((name, "-"))
            if inner and behind in touched_ and offset + inner.size * int(match[2] or 1) == behind:
                source = Path(inner.file).name.lower() if "-" in inner.name.split("::") else "-"
                yield Proof(Class("", inner.name, source, False), inner.size, "place", "function", touched_[behind])


# the marks ------------------------------------------------------------------------------------------------------------


CLASS_END = re.compile(r"(\s*\};)(?: // SIZE\([\w:]+, 0x[0-9a-f]+\))?((?: //.*)?\n)")


def proven() -> dict[tuple[str, str], int]:
    return {(row["class"], row["source"]): int(row["size"], 16) for row in tsv.read(TABLE)}


def marked(file: str, sizes: dict[tuple[str, str], int]) -> tuple[str, int, list[Ours]]:
    """The text of the file with a mark at the end of each class that has a size, how many there are, and the classes that take none."""
    lines, count, without = (ROOT / file).read_text("latin-1").splitlines(keepends=True), 0, []
    for class_, ours in classes().items():
        if ours.file == file:
            end = CLASS_END.fullmatch(lines[ours.end - 1])
            if end:
                mark_ = f" // SIZE({ours.name.split('::')[-1]}, {sizes[class_]:#x})" if class_ in sizes else ""
                lines[ours.end - 1] = end[1] + mark_ + end[2]
                count += bool(mark_)
            elif class_ in sizes:
                without.append(ours)
    return "".join(lines), count, without


def mark(paths: list[str]) -> None:
    sizes, asked = proven(), [(ROOT / path).resolve() for path in paths]
    total = changed = 0
    for file in sorted({ours.file for ours in classes().values()}):
        if any((ROOT / file).is_relative_to(path) for path in asked):
            text, count, without = marked(file, sizes)
            total += count
            changed += tsv.write_if_changed(ROOT / file, text.encode("latin-1"))
            for ours in without:
                print(f"[sizes] {file}:{ours.end}: no mark for {ours.name}, its brace does not stand alone with a semicolon")
    print(f"[sizes] {total} marks; {changed} files changed")


def old_marks() -> list[str]:
    """The files whose marks are not those of the table. A file without any is not asked."""
    sizes = proven()
    return [file for file in sorted({ours.file for ours in classes().values()})
            if " // SIZE(" in (text := (ROOT / file).read_text("latin-1")) and marked(file, sizes)[0] != text]


# the table ------------------------------------------------------------------------------------------------------------


def sorted_out(proofs: list[Proof]) -> dict[tuple[str, str], list[Proof]]:
    found = defaultdict(list)
    for proof in proofs:
        if not proof.class_.template and not proof.class_.name.startswith("std::"):
            found[key(proof.class_)].append(proof)
    return found


def weak(proof: Proof) -> bool:
    return proof.kind in ("base", "place", "derived")


def differs(proof: Proof, ours: Ours) -> bool:
    if proof.kind == "list":                    # the node is filled up to a multiple of 4
        return proof.size != (ours.size + 3) // 4 * 4
    return proof.size < ours.size if weak(proof) else proof.size != ours.size


def best(proofs: list[Proof], ours: Ours) -> tuple[Proof, int] | None:
    """The strongest proof, and how many there are of its kind."""
    good = [proof for proof in proofs if proof.size == ours.size]
    order = sorted(good, key=lambda proof: (KINDS.index(proof.kind), proof.named != "types", proof.at))
    return (order[0], sum(proof.kind == order[0].kind for proof in good)) if order else None


def line(proof: Proof) -> str:
    return f"{proof.size:#x} {proof.kind} {proof.at + image().base:#010x} (named by {proof.named})"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 sizes", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("classes", nargs="*", metavar="CLASS")
    parser.add_argument("--write", action="store_true")
    parser.add_argument("--mark", nargs="+", metavar="PATH")
    args = parser.parse_args(argv)
    if args.mark:
        mark(args.mark)
        return 0
    proofs, places, named = gather()
    found = sorted_out([*proofs, *of_places(places)])
    if args.classes:
        for name in args.classes:
            for (class_, source), rows in found.items():
                if class_ == name:
                    ours = classes().get((class_, source))
                    where = f"ours {ours.size:#x}, {ours.file}:{ours.line}" if ours else "not in our source"
                    print(f"{class_} {source}: {where}")
                    for text in dict.fromkeys(line(proof) for proof in sorted(rows, key=lambda proof: (KINDS.index(proof.kind), proof.at))):
                        print(f"  {text}")
        return 0
    rows, wrong, absent = [], [], []
    for (class_, source), all_ in sorted(found.items()):
        ours = classes().get((class_, source))
        if ours is None:
            absent.append((class_, source, all_))
            continue
        bad = [proof for proof in all_ if differs(proof, ours)]
        if bad:
            wrong.append((ours, bad))
        if top := best(all_, ours):
            proof, count = top
            rows.append((class_, source, f"{proof.size:#x}", proof.kind, proof.named, f"{proof.at + image().base:#010x}", count))
    for ours, bad in wrong:
        print(f"[sizes] {ours.name}: {ours.size:#x} in {ours.file}:{ours.line}, but")
        for text in dict.fromkeys(map(line, bad)):
            print(f"          {text}")
    for class_, source, all_ in absent:
        print(f"[sizes] {class_} {source}: not in our source; {line(all_[0])}")
    false = [(rva, name, proof, classes()[key(proof.class_)].size) for rva, name, proof in named
             if key(proof.class_) in classes() and proof.size != classes()[key(proof.class_)].size]
    for rva, name, proof, size in false:
        print(f"[sizes] {rva + image().base:#010x} divides by {proof.size:#x}, but {proof.class_.name} has {size:#x}: not {name}")
    if args.write:
        tsv.write(TABLE, HEADER, rows, BANNER)
    for file in old_marks() if TABLE.is_file() else ():
        print(f"[sizes] {file}: its marks are not those of the table; homm4 sizes --mark {file}")
    kinds = defaultdict(int)
    for row in rows:
        kinds[row[3]] += 1
    print(f"[sizes] {len(rows)} of {len(classes())} classes proven: " + ", ".join(f"{kinds[kind]} {kind}" for kind in KINDS)
          + f"; {len(wrong)} with a difference, {len(absent)} not in our source; "
          f"{len(false)} of {len(named)} names of vectors' functions do not fit")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
