"""homm4.census.import_symbols - bring the names of homm4-symbols over, once.

    homm4 import-symbols DIR --commit C

    homm4-symbols at C  -->  config/symbols/functions.tsv   functions of Complete
                        -->  config/symbols/data.tsv        vftables, RTTI records, data
                        -->  config/symbols/units.tsv       the debug map's objects in link order
                        -->  config/symbols/shapes.tsv      sizes and calls of the debug build's functions

DIR is read with `git show`, so uncommitted work there cannot slip in, and no
other module knows it exists. A wrong name is corrected there and imported
again; config/symbols is never edited.

    tier   A  proved    B  strong evidence    C  likely      (as homm4-symbols defines them)
    kind   ordinary, static, inline   as the debug map says
           init      static initialization: name$init, $ctor, $atexit, $dtor, $tinit
           thunk     adjusts `this` and jumps: name$adjustor0x10, name$jump
           library   C and C++ runtime
           -         no counterpart in the debug map
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
from bisect import bisect_left
from collections import Counter

from homm4.core import linker_map, tables, tsv
from homm4.core.project import SPEC

TARGET = "maps/complete-3.0"
MAP = "symbols/heroes4_debug.map"
SOURCES = (f"{TARGET}/target.json", f"{TARGET}/names.tsv",
           "symbols/symbols.tsv", "symbols/objs.tsv", "symbols/dyninit.tsv", MAP)
#: The game's own objects have no library in the debug map. These two libraries are the game's as well.
OWN = ("", "zlib", "comm_library")
INIT = re.compile(r"\$(init|ctor|atexit|dtor|tinit|tatexit|tdtor)\d*$|^_\$E\d+$")
THUNK = re.compile(r"\$(jump|adjustor0x[0-9a-f]+)$")


def unit(object_: str) -> str:
    return object_.removesuffix(".obj") or "-"


def declared(row: dict[str, str]) -> str:
    """ordinary, static or inline, as the debug map marks a function."""
    return "inline" if row["inline"] == "1" else "static" if row["static"] == "1" else "ordinary"


def shapes(symbols: list[dict[str, str]], fixups: list[int]) -> list[tuple[str, str, str, str, str]]:
    """The rows of shapes.tsv: the game's functions in the order of the debug build."""
    functions = sorted((row for row in symbols if row["kind"] == "func" and row["lib"] in OWN),
                       key=lambda row: int(row["rva"], 16))
    places = {(row["rva"], row["mangled"]) for row in functions}
    found = []
    for row in functions:
        name, start = row["mangled"], int(row["rva"], 16)
        if name.startswith("??_E") and (row["rva"], "??_G" + name[4:]) in places:
            continue                        # a second name that no object defines: see model.destructor
        size = int(row["size"], 16)
        calls = fixups[bisect_left(fixups, start):bisect_left(fixups, start + size)]
        found.append((unit(row["obj"]), "init" if INIT.search(name) else declared(row), f"{size:#x}",
                      name, " ".join(f"{at - start:x}" for at in calls) or "-"))
    return found


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 import-symbols", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("directory", help="a checkout of homm4-symbols")
    parser.add_argument("--commit", required=True)
    args = parser.parse_args(argv)

    def git(*arguments: str) -> bytes:
        return subprocess.run(["git", "-C", args.directory, *arguments], check=True, capture_output=True).stdout

    commit = git("rev-parse", f"{args.commit}^{{commit}}").decode().strip()
    data = {path: git("show", f"{commit}:{path}") for path in SOURCES}
    target = json.loads(data[f"{TARGET}/target.json"])
    link = SPEC["inputs"]["retail"]["same_link_as"]
    if link not in json.dumps(target):
        raise SystemExit(f"{TARGET}/target.json does not describe the executable {link[:16]}...")
    rows = {path: tsv.parse(body.decode(), path) for path, body in data.items() if path.endswith(".tsv")}

    symbols = {row["id"]: row for row in rows["symbols/symbols.tsv"]}

    def kind(name: str, map_id: str) -> str:
        row = symbols.get(map_id)
        if INIT.search(name):
            return "init"
        if THUNK.search(name):
            return "thunk"
        if row is None:
            return "-"
        if row["lib"] not in OWN:
            return "library"
        return declared(row)

    names = rows[f"{TARGET}/names.tsv"]
    found = {int(row["rva"], 16): (row["tier"], kind(row["name"], row["map_id"]), unit(row["obj"]), row["name"])
             for row in names if row["kind"] == "func"}
    named = {int(row["rva"], 16): (row["tier"], row["name"]) for row in names if row["kind"] != "func"}
    ends = {unit(row["obj"]) for row in rows["symbols/dyninit.tsv"] if row["role"] == "tinit" and not row["lib"]}
    objects = [(unit(row["obj"]), row["lib"] or "-", "yes" if unit(row["obj"]) in ends else "no")
               for row in rows["symbols/objs.tsv"] if row["lib"] in ("", "zlib")]

    banner = f"Written by `homm4 import-symbols` from homm4-symbols at {commit}.\nDo not edit: correct a name there and import again.\n"
    banner += "".join(f"\n{hashlib.sha256(data[path]).hexdigest()[:16]}  {path}" for path in SOURCES)
    tsv.write(tables.SYMBOLS / "functions.tsv", ["rva", "tier", "kind", "unit", "name"],
              ((f"{rva:#x}", *found[rva]) for rva in sorted(found)), banner)
    tsv.write(tables.SYMBOLS / "data.tsv", ["rva", "tier", "name"],
              ((f"{rva:#x}", *named[rva]) for rva in sorted(named)), banner)
    tsv.write(tables.SYMBOLS / "units.tsv", ["unit", "lib", "template_statics"], objects,
              banner + "\n\ntemplate_statics: the object ends with the initializer of <locale>'s template statics.")
    debug = shapes(rows["symbols/symbols.tsv"], linker_map.relative_fixups(data[MAP].decode("ascii")))
    tsv.write(tables.SYMBOLS / "shapes.tsv", ["unit", "kind", "size", "name", "calls"], debug,
              banner + "\n\nThe game's functions of the debug build, by address. An inline function stands once, under the first"
              "\nobject that holds it. size: up to the next function, padding included. calls: the offsets of the"
              "\nrelative fields, hexadecimal.")
    for what, table in (("tiers", 0), ("kinds", 1)):
        count = Counter(row[table] for row in found.values())
        print(f"[import-symbols] {len(found):,} functions, {what}: "
              + ", ".join(f"{number:,} {key}" for key, number in sorted(count.items())))
    print(f"[import-symbols] {len(named):,} data names, {len(objects)} objects, {len(debug):,} shapes of the debug build, "
          f"from {commit[:12]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
