"""homm4.model - every name of every address, joined once.

    build/gen/claims/*.tsv          what our source says        origin  source
    config/symbols/functions.tsv    what the debug map says             symbols
    config/symbols/data.tsv         vftables, RTTI                      symbols
    config/retail/runtime-map.tsv   the C and C++ runtime               runtime
    config/retail/names.tsv         vendor code and data, by hand       retail
    config/retail/smartheap.tsv     SmartHeap, where the map is silent  retail
    config/retail/folds.tsv         functions folded by the linker      retail
                 |
                 v
    build/gen/symbol_names.tsv      rva kind scope origin name

The source owns what is written: its name replaces an imported one, and where a
tier A or B name differs that is printed as a finding, because signatures did
change between the debug map and Complete. Two claims on one address, a claim
that is not a function start, and a wrong size stop the stage.

    kind   function, data       the name of the address
           fold                 a further name of a function's address
    scope  -                    any unit may use the name
           <unit>               a static of that unit
"""
from __future__ import annotations

import argparse
import re
from collections import Counter, defaultdict
from functools import cache
from pathlib import Path

from homm4.compile import cc, placements
from homm4.compile.claims import CLAIMS
from homm4.core import tables, tsv
from homm4.core.image import own as of_image, path as image_path
from homm4.core.exact_link import plain  # noqa: F401  the exact link of the source branch needs it, too
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources

OUTPUT = ROOT / image_path("build/gen/symbol_names.tsv")
#: How a member's name spells its access: private, protected, public virtual.
ACCESS = re.compile(r"@@([EMU])(?=[A-D]E)")
#: How a DLL names a __stdcall function that it exports without a .def file: _AIL_startup@0.
DECORATED = re.compile(r"^_(\w+)@\d+$")


def encoded(number: int) -> str:
    """A number as decorated names write it: 1 is `0`, 16 is `BA@`."""
    if 1 <= number <= 10:
        return str(number - 1)
    digits = ""
    while number:
        digits = chr(ord("A") + number % 16) + digits
        number //= 16
    return (digits or "A") + "@"


def thunk(name: str, code: bytes) -> str | None:
    """The compiler's name of a thunk that homm4-symbols calls name$adjustor0x10 or name$jump.

        sub ecx, 16 ; jmp f                 ?f@c@@UAEXXZ -> ?f@c@@WBA@AEXXZ
        sub ecx, [ecx - 4] ; jmp f          ?f@c@@UAEXXZ -> ?f@c@@$4PPPPPPPM@A@AEXXZ
    """
    name, _, _ = name.rpartition("$")
    name = name.replace("??_G", "??_E", 1)      # a deleting destructor is reached through ??_E
    by_table = code[:3] == b"\x2b\x49\xfc"
    rest = code[3:] if by_table else code
    if rest[:2] == b"\x83\xe9":
        change, rest = rest[2], rest[3:]
    elif rest[:2] == b"\x81\xe9":
        change, rest = int.from_bytes(rest[2:6], "little"), rest[6:]
    else:
        change = 0
    if rest[:1] != b"\xe9" or not (by_table or change):
        return None
    access = {"E": "$0", "M": "$2", "U": "$4"} if by_table else {"E": "G", "M": "O", "U": "W"}
    table = "PPPPPPPM@" if by_table else ""
    result, count = ACCESS.subn(lambda match: f"@@{access[match[1]]}{table}{encoded(change)}", name, count=1)
    return result if count else None


class Names:
    """The table as one unit sees it: statics of other units carry their unit's name."""

    def __init__(self, unit: str, image: Pe):
        self.addresses: dict[str, int] = {}
        self.names: dict[int, str] = {}
        for row in tsv.read(OUTPUT):
            rva, name = int(row["rva"], 16), plain(row["name"])
            if row["scope"] in ("-", unit):
                if row["scope"] == unit or name not in self.addresses:
                    self.addresses[name] = rva
            else:
                name = f"{row['scope']}:{name}"
            if row["kind"] != "fold":
                self.names[rva] = name
        for rva, (_, name) in image.imports().items():
            if name.startswith("#") and rva in self.names:       # by number: config/retail/names.tsv knows its name
                name = re.sub(r"@\d+$", "", self.names[rva])
            else:
                name = "__imp__" + DECORATED.sub(r"\1", name)
            self.names[rva] = name
            self.addresses[name] = rva

    def address(self, name: str) -> int | None:
        if name.startswith("__imp__"):
            name = re.sub(r"@\d+$", "", name)
        return self.addresses.get(plain(name))

    def main(self, rva: int) -> str | None:
        return self.names.get(rva)


@cache
def claims_of(source: Path) -> set[int]:
    """The addresses that the VA and DATA_AT lines of a file claim."""
    text = source.read_text(encoding="utf-8", errors="replace") if source.is_file() else ""
    return {int(address, 16) - 0x400000 for address in re.findall(r"\b(?:VA|DATA_AT)\((0x[0-9a-fA-F]+)", text)}


@cache
def is_old(unit: str) -> bool:
    """Whether a fast build left the unit's table as it was before its sources changed."""
    record = cc.BASE / f"{unit}.obj.key"
    return not record.is_file() or record.read_text() != cc.wanted(unit, cc.flags_of(unit))


def main(argv: list[str] | None = None) -> int:
    argparse.ArgumentParser(prog="homm4 model", description=__doc__,
                            formatter_class=argparse.RawDescriptionHelpFormatter).parse_args(argv)
    image, functions = Pe(VIEW), {function.rva: function for function in tables.functions()}
    own = {rva for rva, name in tables.names().items() if name.kind == "static"}
    claimed: dict[int, tuple[str, str, str]] = {}           # rva -> scope, name, where
    data: dict[int, tuple[str, str, str]] = {}
    owner: dict[int, str] = {}
    compiled = [unit for unit in sources() if (CLAIMS / f"{unit}.tsv").is_file()]
    # Another image: a function that LINK folded with another has several of our names there. The first is the name of the
    # address, the others are folds.
    folded_here: list[tuple[int, str, str]] = []
    placed = placements.read()
    derived: set[int] = set()               # claimed by that table, not by a VA line
    for unit in compiled:
        for row in tsv.read(CLAIMS / f"{unit}.tsv"):
            if row["rva"] == "-":
                continue
            rva, where = int(row["rva"], 16), f"{row['file']}:{row['line']}"
            if row["file"] != "-" and of_image(ROOT / row["file"]) and rva not in claims_of(ROOT / row["file"]):
                continue                    # a fast build leaves the tables of the other units as they are
            private = (row["kind"] in ("init", "static") or row["name"].startswith("_$") or rva in own
                       or (unit, plain(row["name"])) in placed)       # a static of the unit, by the table of another image
            entry = (unit if private else "-", row["name"], where)
            table = data if row["kind"] in ("data", "static") else claimed
            # Only the line differs: a header has changed since one of the two tables was made.
            if rva in table and (*table[rva][:2], table[rva][2].split(":")[0]) != (*entry[:2], row["file"]):
                if table is claimed and row["file"] != "-" and not of_image(ROOT / row["file"]):
                    if entry[:2] != table[rva][:2]:
                        folded_here.append((rva, *entry[:2]))
                    continue
                if is_old(unit):
                    continue
                if table is claimed and rva in derived and row["file"] != "-":
                    folded_here.append((rva, *table[rva][:2]))      # the image's own line names the address, whichever unit is read first
                    derived.discard(rva)
                elif not is_old(owner[rva]):
                    raise SystemExit(f"[model] {rva + image.base:#x} is claimed twice: {table[rva][1]} at "
                                     f"{table[rva][2]}, {row['name']} at {where}, of {unit}")
            if table is claimed and (rva not in functions or functions[rva].size != int(row["size"], 16)):
                known = f"has size {functions[rva].size:#x}" if rva in functions else "is no function"
                raise SystemExit(f"[model] {where}: VA({rva + image.base:#010x}, {row['size']}): the address {known}")
            table[rva], owner[rva] = entry, unit
            if row["file"] != "-" and not of_image(ROOT / row["file"]):
                derived.add(rva)
    imported, statics, untranslated = {}, set(), 0
    for rva, name in tables.names().items():
        text = name.name
        if name.kind == "thunk":
            text = thunk(text, image.read(rva, 16))
        elif not re.match(r"[?_@](?!_[a-z]+call )", text) or name.kind == "init":
            text = None                     # a description, or a name of homm4-symbols' own
        elif rva in functions:
            text = placements.destructor(text, image.read(rva, functions[rva].size))
        if text is None:
            untranslated += 1
        else:
            imported[rva] = text
            if name.kind == "static":
                statics.add(rva)
    rows = [(rva, "function", scope, "placement" if rva in derived else "source", name)
            for rva, (scope, name, _) in claimed.items()]
    rows += [(rva, "data", scope, "source", name) for rva, (scope, name, _) in data.items()]
    taken = claimed.keys() | data.keys()
    units = {"-"} | {unit.unit for unit in tables.link_order()}
    numbered = {(scope, name) for scope, name, _ in claimed.values() if re.match(r"_\$E\d+$", name)}
    for rva, kind, unit, name in tables.by_hand():
        if (unit, name) in numbered:        # VC6 counts these on: another number since a header of the unit changed
            print(f"[model] {tables.BY_HAND.name}: {unit}: {name} is another function now, "
                  f"the row of {rva + image.base:#x} needs its new number")
            continue
        if rva in taken:
            raise SystemExit(f"[model] {rva + image.base:#x} is claimed in the source and named in {tables.BY_HAND.name}")
        if unit not in units:
            raise SystemExit(f"[model] {tables.BY_HAND.name}: {name}: no unit {unit}")
        if (kind == "function") != (rva in functions):
            raise SystemExit(f"[model] {tables.BY_HAND.name}: {name}: {rva + image.base:#x} is "
                             + ("no function" if kind == "function" else f"a function, not {kind}"))
        rows.append((rva, kind, unit, "retail", name))
    taken |= {rva for rva, *_ in rows}
    # Another image: what its table of placements knows of the things that no claim of a compiled unit names.
    named = {(row[2], plain(row[4])) for row in rows} | {(scope, plain(name)) for _, scope, name in folded_here}
    for (scope, name), (rva, _, kind) in sorted(placed.items(), key=lambda item: (item[1][0], item[0])):
        if (scope, name) in named:
            continue
        if rva not in taken:
            rows.append((rva, kind, scope, "placement", name))
            taken.add(rva)
        else:                           # also two names of one variable: a text and an array that holds it
            folded_here.append((rva, scope, name))
    # What our objects say of the image goes before a name that was imported for it, also for a function that LINK folded.
    named = {(row[2], plain(row[4])) for row in rows} if placed else set()
    named |= {(scope, plain(name)) for _, scope, name in folded_here}
    rows += [(rva, "function", tables.unit_of(rva) if rva in statics else "-", "symbols", name)
             for rva, name in imported.items() if rva in functions and rva not in taken and ("-", plain(name)) not in named]
    taken |= imported.keys()
    rows += [(rva, "function", "-", "retail", name) for rva, name in tables.smartheap().items() if rva not in taken]
    # The bytes of a short function of the runtime fit several places: then our objects say which one it is. They also
    # fit several names (the deleting destructors of one library object): a name found by hand has its proof elsewhere.
    by_hand = {plain(name) for _, _, _, name in tables.by_hand()}
    runtime = {rva: name for rva, name in tables.runtime().items() if plain(name) not in by_hand}
    fits = Counter(runtime.values())
    rows += [(rva, "function", "-", "runtime", name) for rva, name in runtime.items()
             if rva not in taken and not (fits[name] > 1 and ("-", plain(name)) in named)]
    rows += [(rva, "data", "-", "symbols", name) for rva, name in tables.data_names().items() if rva not in taken]
    places = defaultdict(set)
    for rva, _, scope, origin, name in rows:
        places[scope, plain(name)].add((rva, origin))
    # The linker keeps one copy of a name, so at most one of several addresses is right.
    twice = {key for key, found in places.items() if len(found) > 1}
    for scope, name in sorted(twice):
        if any(origin in ("source", "retail") for _, origin in places[scope, name]):
            raise SystemExit(f"[model] {name} is named at " + " and ".join(
                f"{rva + image.base:#x} ({origin})" for rva, origin in sorted(places[scope, name])))
    dropped = sum((scope, plain(name)) in twice for _, _, scope, _, name in rows)
    rows = [row for row in rows if (row[2], plain(row[4])) not in twice]
    rows += [(rva, "fold", "-", "retail", name) for rva, name in tables.folds()]
    rows += [(rva, "fold", scope, "placement", name) for rva, scope, name in dict.fromkeys(folded_here)
             if (scope, plain(name)) not in twice]
    tsv.write(OUTPUT, ["rva", "kind", "scope", "origin", "name"],
              ((f"{rva:#x}", *rest) for rva, *rest in sorted(rows)))

    folded = {(rva, plain(name)) for rva, name in tables.folds()}
    changed = [(rva, name, where) for rva, (_, name, where) in claimed.items()
               if rva in imported and tables.names()[rva].tier in "AB"
               and plain(name) != plain(imported[rva]) and (rva, plain(imported[rva])) not in folded
               and not any(change.covers("types", owner[rva], plain(imported[rva])) for change in tables.changes())]
    for rva, name, where in sorted(changed):
        print(f"[model] FINDING {rva + image.base:#x} {where}: the source says {name}, "
              f"homm4-symbols (tier {tables.names()[rva].tier}) {imported[rva]}")
    named = {rva for rva, kind, *_ in rows if kind == "function"}
    origins = Counter(origin for _, kind, _, origin, _ in rows if kind == "function")
    print(f"[model] {len(named):,} of {len(functions):,} functions have a name ("
          + ", ".join(f"{count:,} {origin}" for origin, count in origins.most_common())
          + f"); {untranslated:,} imported ones are descriptions; "
          f"{dropped} stood at several addresses and are left out")
    if missing := len(sources()) - len(compiled):
        print(f"[model] {missing} of {len(sources())} units were not compiled yet: their names are those of homm4-symbols")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
