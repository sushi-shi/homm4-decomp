"""homm4 link - link our objects as the original was linked.

    homm4 link              LINK's unresolved symbols, sorted by cause
    homm4 link --debug      the debug objects, for the map that `homm4 debug-map` compares: debug_link.py
    homm4 link --force      write the executable although symbols are missing (LINK /FORCE:UNRESOLVED): only to look at it

    objdiff/base/*.obj  in the order of link-order.tsv --+
    zlib's objects ------------------------> zlib.lib ---+
    vendor-imports.tsv, stand-ins.tsv -----> *.lib ------+--LINK 6.00--> build/link/heroes4.exe, heroes4.map
    src/game/heroes4.rc --RC.EXE---------> heroes4.res --+               build/link/unresolved.tsv
    src/game/gamespy_*.c --CL.EXE--------> *.obj --------+
    CALLED ------------------------------> called.obj ---+
    the libraries of Visual C++ and of DirectX 8.0 ------+

It takes the objects of the last build and says how many are older than their sources. The resource script and three small C files
are no units, since they have no functions to compare: it compiles them here.

The order of the libraries follows from the executable. LINK loads what is missing from one library after another, and what
it loads goes to the end of .text, of the import descriptors and of the Rich header:

    import descriptors  WSOCK32 KERNEL32 USER32 GDI32 ADVAPI32 ole32 | DDRAW WINMM DSOUND binkw32 mss32 VERSION
    .text               the game | zlib | DDRAW DSOUND | mss32 | VERSION | SmartHeap | LIBCMT LIBCPMT
    Rich header         the game | Windows | zlib | DirectX, its GUIDs | Bink, Miles | SmartHeap | the runtime

KERNEL32 to ole32 stand as in every new project of Visual C++ 6, so that whole line is here. KERNEL32 and USER32 have a second run
of names behind VERSION's: what only SmartHeap and the runtime need, found when LINK came round again.

LIBCMT stands before LIBCPMT. A C++ object that includes a header of the standard library names LIBCPMT first, a C object only
LIBCMT and OLDNAMES. The Rich header says that a C object was loaded before all C++ objects. We do not have it, so the options name
its two libraries.

The original had nine objects of the game's C compiler. LINK dropped all their functions, since nobody calls them, and kept their
data. Seven are probably the GameSpy library, behind windows_game, the last C++ object. Three of these hold what stands in .data; we
have written it from the program's bytes. Six are missing, and with them 2,876 bytes of .bss and two pointers
(config/retail/gaps.tsv).

What they imported counts, too. LINK sorts the imports by DLL with the qsort of its MSVCRT.DLL, those included that it drops later.
The order of the original's import tables comes out for few sets of dropped imports, and one of them has the Rich header's sum:
13 of WSOCK32, 3 of KERNEL32, one each of USER32, ole32 and mss32, and 7 of KERNEL32 that only the libraries need. LIBCMT's
strncpy, _strdup, tolower, strchr and clock stand in front of the entry point: these objects were the first to name them, the last
on the line. clock brings GetSystemTimeAsFileTime into the import table. So one more object stands behind the three. It holds only
these five names, as a stand-in for what the dropped functions called: LINK takes them out of LIBCMT where the original's did.

    cause of an unresolved symbol
    wrong name     we have the function or variable with another type or as a static, and the map of 2002 does not know this name
    no function    nobody has written it; where the original's LINK kept an equal function, the note names it
    no data        nobody has defined it
    library        a name of Windows, the runtime or a vendor's library
"""
from __future__ import annotations

import argparse
import re
from collections import Counter, defaultdict
from pathlib import Path

from homm4 import model
from homm4.build import debug_link, vendor
from homm4.compile import cc
from homm4.core import coff, resources, tables, tsv, wine
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC, find_ci, sources, toolchain

FOLDER = ROOT / "build/link"
IMAGE = FOLDER / "heroes4.exe"
UNRESOLVED = FOLDER / "unresolved.tsv"
SCRIPT = ROOT / "src/game/heroes4.rc"
#: Files of GameSpy's library in C, in the order of their data. LINK kept nothing else of them.
DATA_ONLY = ("gamespy_query", "gamespy_md5", "gamespy_platform")
#: What functions of the C objects called that LINK dropped, in the order in which LIBCMT's objects stand.
CALLED = ("_strncpy", "__strdup", "_tolower", "_strchr", "_clock")
#: Seconds. LINK needs three minutes alone, and the machine is shared.
LIMIT = 1800
OPTIONS = ("/NOLOGO", "/SUBSYSTEM:WINDOWS", "/INCREMENTAL:NO", "/OPT:REF", "/MACHINE:IX86",
           "/DEFAULTLIB:LIBCMT", "/DEFAULTLIB:OLDNAMES")
LIBRARIES = ("wsock32", "kernel32", "user32", "gdi32", "winspool", "comdlg32", "advapi32", "shell32", "ole32", "oleaut32", "uuid",
             "odbc32", "odbccp32", "zlib", "ddraw", "winmm", "dsound", "dxguid", "binkw32", "mss32", "version", "haw32m")
#: `x.obj : error LNK2001: unresolved external symbol "int __cdecl f(void)" (?f@@YAHXZ)`; a C name stands alone.
MISSING = re.compile(r"^(\S+) : (?:error|warning) LNK2001: unresolved external symbol (?:.* \((\S+)\)|(\S+))$")
#: The qualified name inside a decorated one.
ENTITY = re.compile(r"\?.+?@@+")
#: A static, or what stands in an unnamed namespace: the name is all that is left of it.
LOCAL = re.compile(r"_([A-Za-z]\w*)|\?(\w+)@\?%")
CAUSES = ("wrong name", "no function", "no data", "library")


def stale() -> list[str]:
    """The units whose object is older than its sources."""
    return [unit for unit in sources()
            if not (record := cc.BASE / f"{unit}.obj.key").is_file() or record.read_text() != cc.wanted(unit, cc.flags_of(unit))]


def definitions() -> dict[str, set[str]]:
    """The qualified name of everything in our objects that has one -> its decorated names. A static counts as a global one."""
    found = defaultdict(set)
    for unit in sources():
        for symbol in coff.Coff.read(cc.BASE / f"{unit}.obj").symbols:
            if symbol.section <= 0 and not symbol.common:
                continue
            if match := LOCAL.match(symbol.name):
                found[f"?{match[1] or match[2]}@@"].add(f"{symbol.name} in {unit}")
            elif symbol.storage == coff.EXTERNAL and (match := ENTITY.match(symbol.name)):
                found[match[0]].add(symbol.name)
    return found


def causes(missing: dict[str, set[str]]) -> list[tuple[str, ...]]:
    """(cause, name, its address in the executable, its unit in the map of 2002, who needs it, what we or the original have)"""
    ours, places, kept = definitions(), {}, {}
    homes = {row["name"]: row["unit"] for file in ("shapes.tsv", "variables.tsv") for row in tsv.read(tables.SYMBOLS / file)}
    for row in tsv.read(model.OUTPUT):
        places.setdefault(row["name"], row)
        if row["kind"] == "function":
            kept[row["rva"]] = row["name"]
    rows = []
    for name, users in missing.items():
        place, match = places.get(name, {"rva": "-", "kind": "-"}), ENTITY.match(name)
        others = " ".join(sorted(ours[match[0]])) if match else ""
        if match is None:
            cause = "library"
        elif others and name not in homes:
            cause = "wrong name"
        else:
            cause = "no data" if name[match.end():][:1] in "0123" else "no function"
        note = others or (kept.get(place["rva"]) if place["kind"] == "fold" else None) or "-"
        rows.append((cause, name, place["rva"], homes.get(name, "-"), " ".join(sorted(users)), note))
    return sorted(rows, key=lambda row: (CAUSES.index(row[0]), row[1]))


def compile_script() -> Path:
    """The .res of the script. Its binary files come out of the executable, and every resource must be the executable's."""
    folder, out, original = FOLDER / "rc", FOLDER / "heroes4.res", resources.of_image(Pe(VIEW))
    folder.mkdir(parents=True, exist_ok=True)
    text = SCRIPT.read_text()
    (folder / SCRIPT.name).write_text(text)
    for name, statement, file in re.findall(r'^(\d+) (ICON|CURSOR) "(.+)"$', text, re.M):
        kind = resources.GROUP_ICON if statement == "ICON" else resources.GROUP_CURSOR
        group = next(resource for resource in original if (resource.kind, resource.name) == (kind, int(name)))
        (folder / file).write_bytes(resources.picture_file(original, group))
    tree = toolchain(SPEC["toolchain"]["default"])
    out.unlink(missing_ok=True)
    code, said = wine.run([str(find_ci(tree / "bin", "rc.exe")), "/r", f"/fo{wine.windows(out)}", SCRIPT.name], cwd=folder,
                          outputs=[out], INCLUDE=wine.windows(tree / "include"))
    if code:
        raise SystemExit(f"[link] {SCRIPT.name}:\n{said}")
    # GOG added the manifest.
    if wrong := set(resources.of_script(out.read_bytes())) ^ {theirs for theirs in original if theirs.kind != resources.MANIFEST}:
        raise SystemExit(f"[link] {SCRIPT.name} and the executable differ in " + ", ".join(sorted(map(str, wrong))))
    return out


def compile_data(name: str) -> str:
    """The object of a C file that has only data, with the flags of the game."""
    out = FOLDER / f"{name}.obj"
    wine.gather()
    wine.tool("cl.exe", ["/c", "/O2", "/MT", "/DNDEBUG", f"/Fo{out.name}", wine.drive(ROOT / f"src/game/{name}.c")], out)
    return out.name


def called() -> str:
    """An object without code or data that asks for the names of CALLED."""
    out = FOLDER / "called.obj"
    out.write_bytes(coff.Coff([], [coff.Symbol(name, 0, 0, coff.FUNCTION_TYPE, coff.EXTERNAL) for name in CALLED]).write())
    return out.name


def run(force: bool) -> tuple[int, str]:
    """Write the libraries and the command, and start LINK: its exit code and what it said."""
    order = [unit for unit in tables.link_order() if unit.unit in sources()]
    FOLDER.mkdir(parents=True, exist_ok=True)
    coff.archive(FOLDER / "zlib.lib", [(f"{unit.unit}.obj", (cc.BASE / f"{unit.unit}.obj").read_bytes())
                                       for unit in order if unit.lib == "zlib"])
    own = vendor.libraries(FOLDER)
    print("[link] cut out of the original: " + ", ".join(f"{name} {size:,} bytes" for name, size in own.items() if size))
    tree = toolchain(SPEC["toolchain"]["default"])
    libraries = vendor.command(LIBRARIES, {"zlib", *own})
    lines = [*OPTIONS, *(["/FORCE:UNRESOLVED"] if force else []), f"/OUT:{IMAGE.name}", f"/MAP:{IMAGE.stem}.map",
             *(f"..\\objdiff\\base\\{unit.unit}.obj" for unit in order if unit.lib != "zlib"), *map(compile_data, DATA_ONLY),
             called(), compile_script().name, *libraries]
    (FOLDER / "heroes4.rsp").write_text("\n".join(lines) + "\n")
    IMAGE.unlink(missing_ok=True)
    return wine.run([str(find_ci(tree / "bin", "link.exe")), "@heroes4.rsp"], cwd=FOLDER, outputs=[IMAGE],
                    clock=Pe(VIEW).stamp, limit=LIMIT, native=True, LIB=vendor.folders())


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 link", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--force", action="store_true", help="write the executable although symbols are missing")
    parser.add_argument("--debug", nargs="?", const="", metavar="FOLDER", help="link the debug objects, those that this checkout lacks from FOLDER")
    args = parser.parse_args(argv)
    if args.debug is not None:
        return debug_link.run(Path(args.debug) if args.debug else None)
    if absent := [unit for unit in sources() if not (cc.BASE / f"{unit}.obj").is_file()]:
        raise SystemExit(f"[link] {len(absent)} units were never compiled: {' '.join(absent[:12])}")
    if old := stale():
        print(f"[link] {len(old)} of {len(sources())} objects are older than their sources")
    code, text = run(args.force)
    (FOLDER / "heroes4.log").write_text(text + "\n")
    missing, other = defaultdict(set), []
    for line in text.splitlines():
        if match := MISSING.match(line.strip()):
            missing[match[2] or match[3]].add(match[1].removesuffix(".obj"))
        else:
            other.append(line)
    rows = causes(missing)
    tsv.write(UNRESOLVED, ["cause", "name", "rva", "home", "users", "note"], rows)
    for line in other[:40]:
        print(f"[link] {line}")
    count = Counter(row[0] for row in rows)
    print(f"[link] {len(rows)} symbols are unresolved" + "".join(f", {count[cause]} {cause}" for cause in CAUSES if count[cause])
          + f": {UNRESOLVED.relative_to(ROOT)}")
    if IMAGE.is_file():
        print(f"[link] {IMAGE.relative_to(ROOT)}: {IMAGE.stat().st_size:,} bytes, the original has {VIEW.stat().st_size:,}")
    return code


if __name__ == "__main__":
    raise SystemExit(main())
