"""homm4.census.library_objects - which objects of which library stand behind a program's own code: `homm4 library-objects`.

    the program + the libraries of its row in config/project.toml  -->  config/retail/KEY/library-objects.tsv

A row is a stretch of .text that one object of a library fills with the sections of one name, as LINK laid them down:

    start     end       library     member       compiler  segment          functions  bytes  by_bytes
    0x2bbd7e  0x2bc3ab  NAFXCW.LIB  strex.obj    11/8569   .text$AFX_AUX    12         1581   12

`by_bytes` of the functions were found by their bytes alone, the others by their place (homm4.census.libraries). A row of the
library `-` is a stretch that no section of these libraries fits: code of another library, which library-zones.tsv names. A
section that stands alone between two such stretches has a library's bytes and is that other library's code; the counts keep
those apart.

It also holds every relocation of the placed sections against the program: a name that two sections use must stand at one
address. Where it does not, the bytes are those of the library, but the function is another one's copy: the toolkit compiles MFC's
status bar anew for a class of its own. Those rows are printed, and the names with one address are counted.

Prints the counts by library and compiler beside those of the program's Rich header; `--write` replaces the table.

`--classes` writes the classes of the library that library-zones.tsv calls `toolkit`, from what the program says of them:

    the type information    name, direct bases, the virtual table      (homm4.census.rtti)
    MFC's CRuntimeClass     the size of an object, for a class with DECLARE_DYNAMIC
    library-zones.tsv       which of the table's functions are the toolkit's own code

    class        size  bases          slots  own  first     derived       start     end       header   object
    SECWorkbook  524   SECMDIFrameWnd  107    60   0x285876  t_main_frame  0x28590a  0x287250  secwb.h  8

`own` of the `slots` functions of its first table stand in the toolkit's stretches, the others are MFC's; `derived` are the
classes of the program itself that name it as a base.

`start` and `end` say where the class's code stands: the largest group of functions that it alone wrote, which are the virtual
functions that no base has and the handlers of its message map, without the short ones that LINK may have folded with another
class's. The toolkit is packed, so no padding shows where an object of the library ends. `object` numbers what is known to be
one object, in the order of the addresses: classes whose stretches overlap, a class inside another, and classes of one header
(toolkit-headers.tsv, from the vendor's published class reference). Two numbers can still be one object.

It writes the virtual tables too, slot by slot (toolkit-virtuals.tsv):

    class        slot  rva       introduced  member                                    code
    SECWorkbook  12    0x2c1a55  CWnd        ?PreTranslateMessage@CWnd@@UAEHPAUtagMSG@@@Z  SECMDIFrameWnd

`introduced` is the first class down the chain of first bases whose table has the slot. For a slot of an MFC class, `member` is
what MFC's own table has there, from the library; a slot that the toolkit introduced has no name in the program. `code` is the
class in that chain whose table first holds this function: the class that wrote it.
"""
from __future__ import annotations

import argparse
import struct
from collections import Counter, defaultdict
from pathlib import Path

from homm4.census import eh, libraries, loading
from homm4.census.rtti import Types
from homm4.core import coff, image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.project import ROOT

TABLE = tables.RETAIL / "library-objects.tsv"
ZONES = tables.RETAIL / "library-zones.tsv"
CLASSES = tables.RETAIL / "toolkit-classes.tsv"
VIRTUALS = tables.RETAIL / "toolkit-virtuals.tsv"
HEADERS = tables.RETAIL / "toolkit-headers.tsv"
#: A function shorter than this may be one that LINK folded with an equal one of another class.
LONG = 32
#: Functions of one class that are farther apart than this are not taken as one stretch.
APART = 0x800
#: MFC's entry of a message map: message, code, first and last id, signature, handler.
MESSAGE = struct.Struct("<6I")
TOOLKIT = "toolkit"
#: How the toolkit's classes begin, also inside a namespace or another class: `Splitter@SECDockBar@@`.
PREFIXES = ("SEC", "Scx")
#: The record of MFC's DECLARE_DYNAMIC in a static link: name, size, schema, creator, base, next.
RUNTIME_CLASS = struct.Struct("<6I")
HEADER = ["start", "end", "library", "member", "compiler", "segment", "functions", "bytes", "by_bytes"]
BANNER = (f"Written by `homm4 library-objects --write` from {Path(image.pin()['path']).name} and the libraries of its row in "
          "config/project.toml. Do not edit.\n\n"
          "A stretch of .text that one object of a library fills with its sections of one name. `by_bytes` of its functions were\n"
          "found by their bytes alone, the others by their place. The library `-` is a stretch that no section of these libraries\n"
          "fits; library-zones.tsv says what stands there.")
REL32 = 0x14
#: In the counts: sections of a library that stand alone inside code of no library.
ALONE = "(alone)"


def stretches(found: list[libraries.Placed], functions: list[tables.Function], end: int) -> list[list]:
    """Rows of the table, by address. The functions between the placed sections are the unknown ones."""
    rows, at = [], found[0].at
    inside = iter(sorted(function.rva for function in functions if function.rva >= at))
    start = next(inside, end)
    for place in found:
        section = place.section
        count = 0
        while start < place.at:                 # functions in front of this section that no section covers
            count, start = count + 1, next(inside, end)
        if count:
            rows.append([at, place.at, "-", "-", "-", "-", count, place.at - at, 0])
        while start < place.at + section.section.size:
            start = next(inside, end)
        key = [section.library, section.member, section.compiler, section.section.name]
        if rows and rows[-1][2:6] == key and not count:
            row = rows[-1]
        else:
            row = [place.at, 0, *key, 0, 0, 0]
            rows.append(row)
        row[1] = at = place.at + section.section.size
        row[6] += len(section.parts)
        row[7] += section.section.size
        row[8] += len(section.parts) * (place.how == libraries.BYTES)
    count = 1 if start < end else 0
    count += sum(1 for _ in inside)
    if count:
        rows.append([at, end, "-", "-", "-", "-", count, end - at, 0])
    return rows


def zones(end: int) -> list[tuple[str, int, int]]:
    """(lib, start, end) of the stretches that library-zones.tsv names."""
    rows = [(row["lib"], int(row["start"], 16)) for row in tables.rows(ZONES)]
    return [(lib, start, stop) for (lib, start), (_, stop) in zip(rows, [*rows[1:], ("-", end)]) if lib != "-"]


def of_toolkit(class_: str) -> bool:
    return not class_.startswith("?$") and any(scope.startswith(PREFIXES) for scope in class_.rstrip("@").split("@"))


def runtime_classes(program: Pe) -> dict[str, tuple[int, str]]:
    """Class -> (size of an object, base), from the records of MFC's DECLARE_DYNAMIC."""
    records = {}
    for name in (".rdata", ".data"):
        section = program.section(name)
        data = program.read(section.rva, section.stored & ~3)
        for offset in range(0, len(data) - RUNTIME_CLASS.size + 1, 4):
            text, size, schema, create, base, _ = RUNTIME_CLASS.unpack_from(data, offset)
            if not (0 < size < 0x4000 and (schema == 0xFFFF or schema < 0x100)) or (create and not program.in_text(create - program.base)):
                continue
            if any(not (found := program.section_at(rva - program.base)) or found.name not in (".rdata", ".data")
                   for rva in (text, *([base] if base else []))):
                continue
            word = program.cstring(text - program.base, 80)
            if len(word) >= 3 and word.isascii() and word.decode().isidentifier():
                records[section.rva + offset] = (word.decode(), size, base - program.base if base else 0)
    return {name: (size, records[base][0] if base in records else "-") for name, size, base in records.values()}


def first_tables(program: Pe, types: Types) -> dict[str, list[int]]:
    """Class -> the functions of its first virtual table, by slot."""
    slots = {}
    for rva in sorted(types.tables):
        table = types.tables[rva]
        if table.offset == 0 and table.class_ not in slots:
            found, at = [], rva
            while program.in_text(program.dword(at) - program.base) and (at == rva or at not in types.tables):
                found.append(program.dword(at) - program.base)
                at += 4
            slots[table.class_] = found
    return slots


def library_tables() -> dict[str, list[str]]:
    """Class -> the decorated names of its virtual table in a library, by slot: `??_7CWnd@@6B@` and its relocations."""
    found = {}
    for compiler, path in libraries.archives():
        for member, body in coff.members(libraries.toolchain(compiler) / path):
            object_ = coff.Coff.parse(body, member)
            for number, section in enumerate(object_.sections, 1):
                for symbol in object_.defined(number):
                    if symbol.name.startswith("??_7") and symbol.name.endswith("@@6B@"):
                        names = [fixup.symbol.name for fixup in sorted(section.relocations, key=lambda fixup: fixup.offset)
                                 if fixup.offset >= symbol.value]
                        found.setdefault(symbol.name[4:-3], names)
    return found


def virtuals(program: Pe) -> list[list]:
    """Rows of toolkit-virtuals.tsv."""
    types = Types(program)
    slots, known = first_tables(program, types), library_tables()
    rows = []
    for class_ in sorted(filter(of_toolkit, slots)):
        chain = [class_]
        while chain[-1] in types.bases and (bases := types.direct(chain[-1])):
            chain.append(bases[0].class_)
        for slot, rva in enumerate(slots[class_]):
            having = [base for base in chain if slot < len(slots.get(base, known.get(base, ())))]
            named = next((known[base][slot] for base in having if base in known and slot < len(known[base])), "-")
            wrote = [base for base in having if base in slots and slots[base][slot] == rva]
            rows.append([class_.rstrip("@"), slot, f"{rva:#x}", having[-1].rstrip("@"), named, wrote[-1].rstrip("@")])
    return rows


def handlers(program: Pe, function: int) -> list[int]:
    """The handlers of the message map that a GetMessageMap returns: `mov eax, offset map; ret`."""
    code = program.read(function, 6)
    if code[0] != 0xB8 or code[5] != 0xC3:
        return []
    _, entries = struct.unpack("<II", program.read(struct.unpack_from("<I", code, 1)[0] - program.base, 8))
    found, at = [], entries - program.base
    while (entry := MESSAGE.unpack(program.read(at, MESSAGE.size)))[4] or entry[5]:
        found.append(entry[5] - program.base)
        at += MESSAGE.size
    return found


def stretches_of(program: Pe, slots: list[list], inside) -> dict[str, tuple[int, int]]:
    """Class -> where the functions stand that it alone wrote."""
    size = {function.rva: function.size for function in tables.functions()}
    wrote = defaultdict(set)
    for class_, _, rva, _, member, code in slots:
        if class_ == code:
            wrote[int(rva, 16)].add(class_)
            if "GetMessageMap" in member:
                for handler in handlers(program, int(rva, 16)):
                    wrote[handler].add(class_)
    by_class = defaultdict(list)
    for rva, owners in wrote.items():
        if len(owners) == 1 and size.get(rva, 0) >= LONG and inside(rva):
            by_class[next(iter(owners))].append(rva)
    found = {}
    for class_, functions in by_class.items():
        groups = [[]]
        for rva in sorted(functions):
            if groups[-1] and rva - groups[-1][-1] - size[groups[-1][-1]] > APART:
                groups.append([])
            groups[-1].append(rva)
        best = max(groups, key=lambda group: sum(size[rva] for rva in group))
        found[class_] = (best[0], best[-1] + size[best[-1]])
    return found


#: Scopes of a class name that are namespaces, not classes.
NAMESPACES = {"nsSysCommandEx", "foundation", "stingray"}


def objects(where: dict[str, tuple[int, int]], headers: dict[str, str]) -> dict[str, int]:
    """Class -> the number of what is known to be one object, by address.

    An object's code is one stretch, so the classes of one header own everything between them; a class whose stretch begins
    inside that of the classes before it is theirs; a class inside another class has the number of that one.
    """
    outer = {class_: scopes[0] for class_ in where
             if (scopes := [scope for scope in class_.split("@")[1:] if scope not in NAMESPACES]) and scopes[0] in where}
    spans = defaultdict(lambda: [1 << 32, 0, []])
    for class_, (start, stop) in where.items():
        if class_ not in outer:
            span = spans[headers.get(class_, class_)]
            span[0], span[1] = min(span[0], start), max(span[1], stop)
            span[2].append(class_)
    numbers, end, count = {}, 0, 0
    for start, stop, members in sorted(spans.values()):
        if not count or start >= end:
            count, end = count + 1, 0
        end = max(end, stop)
        numbers |= dict.fromkeys(members, count)
    return numbers | {class_: numbers[top] for class_, top in outer.items()}


def classes(program: Pe, end: int) -> list[list]:
    """Rows of toolkit-classes.tsv."""
    types, sizes = Types(program), runtime_classes(program)
    stretches = [(start, stop) for lib, start, stop in zones(end) if lib == TOOLKIT]
    headers = {row["class"]: row["header"] for row in tables.rows(HEADERS)}
    where = stretches_of(program, virtuals(program), lambda rva: any(start <= rva < stop for start, stop in stretches))
    numbers = objects(where, headers)
    slots, derived = first_tables(program, types), defaultdict(list)
    for class_ in types.bases:
        if not of_toolkit(class_):
            for base in types.direct(class_):
                if of_toolkit(base.class_):
                    derived[base.class_].append(class_.rstrip("@"))
    rows = []
    typed = set(filter(of_toolkit, types.names.values()))
    # MFC's record has the name without its namespace; a class with a record alone has no virtual table of its own in the program.
    untyped = {name for name in sizes if of_toolkit(name)} - {class_.partition("@")[0] for class_ in typed}
    for class_ in sorted(typed | untyped):
        plain = class_.rstrip("@")
        size, base = sizes.get(class_.partition("@")[0], ("-", "-"))
        bases = " ".join(found.class_.rstrip("@") for found in types.direct(class_)) if class_ in types.bases else base
        own = [rva for rva in slots.get(class_, ()) if any(start <= rva < stop for start, stop in stretches)]
        start, stop = where.get(plain, (0, 0))
        rows.append([plain, size, bases or "-", len(slots.get(class_, ())), len(own), f"{min(own):#x}" if own else "-",
                     " ".join(sorted(derived[class_])) or "-", f"{start:#x}" if stop else "-", f"{stop:#x}" if stop else "-",
                     headers.get(plain, "-"), numbers.get(plain, "-")])
    return rows


def targets(program: Pe, found: list[libraries.Placed]) -> dict[str, Counter]:
    """Name of a relocation -> the addresses that the program has there, with the sections that say so."""
    where = defaultdict(Counter)
    for place in found:
        section = place.section.section
        for fixup in section.relocations:
            if fixup.symbol.storage != coff.EXTERNAL or fixup.kind not in (coff.DIR32, REL32):
                continue
            there, = struct.unpack("<i", program.read(place.at + fixup.offset, 4))
            here, = struct.unpack_from("<i", section.data, fixup.offset)
            target = there - program.base - here if fixup.kind == coff.DIR32 else place.at + fixup.offset + 4 + there - here
            where[fixup.symbol.name][target & 0xFFFFFFFF] += 1
    return where


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 library-objects", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true", help=f"replace {TABLE.relative_to(ROOT)}")
    parser.add_argument("--classes", action="store_true", help=f"write {CLASSES.relative_to(ROOT)} instead")
    parser.add_argument("--copies", action="store_true", help="print the sections whose relocations go elsewhere than the others'")
    args = parser.parse_args(argv)
    program = Pe(ROOT / image.pin()["path"])
    end = eh.Band(program).start
    if args.classes:
        rows = classes(program, end)
        tsv.write(CLASSES, ["class", "size", "bases", "slots", "own", "first", "derived", "start", "end", "header", "object"], rows,
                  f"Written by `homm4 library-objects --classes` from {Path(image.pin()['path']).name}. Do not edit.\n\n"
                  "The classes of the toolkit, as the program's type information, MFC's records of DECLARE_DYNAMIC (`size`) and\n"
                  "library-zones.tsv show them. `own` of the `slots` functions of the class's first virtual table stand in the\n"
                  "toolkit's stretches, the lowest at `first`. `derived`: the classes of the program itself that name it as a base.\n"
                  "`start`, `end`: where the functions stand that the class alone wrote. `header`: toolkit-headers.tsv. `object`: what is\n"
                  "known to be one object of the library, numbered by address; two numbers can still be one object.")
        slots = virtuals(program)
        tsv.write(VIRTUALS, ["class", "slot", "rva", "introduced", "member", "code"], slots,
                  f"Written by `homm4 library-objects --classes` from {Path(image.pin()['path']).name}. Do not edit.\n\n"
                  "The first virtual table of each class of the toolkit, slot by slot. `introduced`: the first class down the chain\n"
                  "of first bases whose table has the slot. `member`: what the table of an MFC class has there in the library; `-` for\n"
                  "a slot that the toolkit introduced. `code`: the class in that chain whose table first holds this function.")
        print(f"[library-objects] wrote {VIRTUALS.relative_to(ROOT)}: {len(slots):,} slots, "
              f"{sum(row[4] != '-' for row in slots):,} with MFC's name, {sum(of_toolkit(row[3]) for row in slots):,} introduced by the toolkit")
        used = [row for row in rows if row[6] != "-"]
        print(f"[library-objects] wrote {CLASSES.relative_to(ROOT)}: {len(rows)} classes, {sum(row[1] != '-' for row in rows)} with a "
              f"size, {len(used)} with a class of the program derived from them, {sum(row[7] != '-' for row in rows)} with a "
              f"stretch of code in {max(row[10] for row in rows if row[10] != '-')} known objects")
        return 0
    found = loading.placed(program, program.text.rva, end)
    rows = stretches(found, tables.functions(), end)
    objects, functions, size, sure = defaultdict(set), Counter(), Counter(), Counter()
    for before, row, after in zip([None, *rows], rows, [*rows[1:], None]):
        # A section of a library between two stretches without one is that other library's code with the same bytes.
        alone = row[2] != "-" and before and after and before[2] == after[2] == "-"
        key = (ALONE, "-") if alone else (row[2], row[4])
        objects[key].add(row[3])
        functions[key] += row[6]
        size[key] += row[7]
        sure[key] += row[8]
    rich = Counter({f"{product}/{build}": count for product, build, count in program.rich()})
    print(f"[library-objects] {image.KEY}: libraries from {found[0].at:#x} to the exception band at {end:#x}, {end - found[0].at:,} bytes")
    for library, compiler in sorted(objects):
        note = f"; the Rich header counts {rich[compiler]} objects of {compiler}" if compiler in rich else ""
        members = f"{len(objects[library, compiler]):>4} objects, " if library not in ("-", ALONE) else " " * 14
        alone = f" ({sure[library, compiler]:,} by their bytes alone)" if library not in ("-", ALONE) else ""
        print(f"[library-objects]   {library:<12} {compiler:<8} {members}{functions[library, compiler]:>5,} functions{alone}, "
              f"{size[library, compiler]:>7,} bytes{note}")
    for zone, start, stop in zones(end):
        inside = [function for function in tables.functions() if start <= function.rva < stop]
        ours = Counter()
        for place in found:
            if start <= place.at < stop:
                ours[place.section.library] += place.section.section.size
        fits = ", ".join(f"{library} {count:,}" for library, count in ours.most_common()) or "none"
        print(f"[library-objects]   {start:#x} {zone:<9} {len(inside):>5,} functions, {sum(f.size for f in inside):>7,} bytes of "
              f"{stop - start:>7,}; sections that fit: {fits}")
    where = targets(program, found)
    apart = {name: places for name, places in where.items() if len(places) > 1}
    print(f"[library-objects] {len(where) - len(apart):,} names of relocations stand at one address each, {len(apart)} at several")
    if args.copies:
        for name, places in sorted(apart.items()):
            print(f"[library-objects]   {name}: " + ", ".join(f"{rva:#x} ({count})" for rva, count in places.most_common()))
    if args.write:
        tsv.write(TABLE, HEADER, ([f"{row[0]:#x}", f"{row[1]:#x}", *row[2:]] for row in rows), BANNER)
        print(f"[library-objects] wrote {TABLE.relative_to(ROOT)}: {len(rows)} rows")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
