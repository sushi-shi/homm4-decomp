"""homm4 link - link our objects as the original was linked.

    homm4 link              LINK's unresolved symbols, sorted by cause
    homm4 link --debug      the debug objects, for the map that `homm4 debug-map` compares: debug_link.py
    homm4 link --exact     a second link of the same objects, in which a copy of LINK is told the original's decisions: exact.py.
                            KINDS, `fold,text` and so on, takes some of them, and --write renews their tables
    homm4 --image editor link   link the campaign editor in build/editor/link
    homm4 link --resources      compile the selected resource script and check it against the original
    homm4 --image editor link --order   write library-order.tsv, the library objects in the order of loading
    homm4 link --force      write the executable although symbols are missing (LINK /FORCE:UNRESOLVED): only to look at it

    objdiff/base/*.obj  in the order of link-order.tsv --+
    zlib's objects ------------------------> zlib.lib ---+
    imports/, vendor/, vendor-objects.tsv -> *.lib ------+--LINK 6.00--> build/link/heroes4.exe, heroes4.map
    src/game/heroes4.rc --RC.EXE---------> heroes4.res --+               build/link/unresolved.tsv
    C_FILES of src/game --CL.EXE---------> *.obj --------+
    the libraries of Visual C++ and of DirectX 8.0 ------+

It takes the objects of the last build and says how many are older than their sources. The resource script and nine small C files
are no units, since they have no functions to compare: it compiles them here.

The order of the libraries follows from the executable. LINK loads what is missing from one library after another, and what
it loads goes to the end of .text, of the import descriptors and of the Rich header:

    import descriptors  WSOCK32 KERNEL32 USER32 GDI32 ADVAPI32 ole32 | DDRAW WINMM DSOUND binkw32 mss32 VERSION
    .text               the game | zlib | DDRAW DSOUND | mss32 | VERSION | SmartHeap | LIBCMT LIBCPMT
    Rich header         the game | Windows | zlib | DirectX, its GUIDs | Bink, Miles | SmartHeap | the runtime

KERNEL32 to ole32 stand as in every new project of Visual C++ 6, so that whole line is here. KERNEL32 and USER32 have a second run
of names behind VERSION's: what only SmartHeap and the runtime need, found when LINK came round again.

LIBCMT stands before LIBCPMT. A C++ object that includes a header of the standard library names LIBCPMT first, a C object only
LIBCMT and OLDNAMES. A C object, smart_heap_first.c, stands in front of all C++ objects.

The original had nine objects of the game's C compiler. LINK dropped all their functions, since nobody calls them, and kept their
data. Two hold a pointer to a variable of SmartHeap. Seven are probably the GameSpy library, behind the last C++ object. Four of these
left nothing but .bss and the names of what they called. Those names count, too:

    import tables   LINK sorts the imports by DLL with the qsort of its MSVCRT.DLL, those included that it drops later, and that
                    sort is not stable: the order within a table tells how many were dropped
    .text           LIBCMT's strncpy, _strdup, tolower, strchr and clock stand in front of the entry point: the C objects were the
                    first to name them, the last on the line. clock brings GetSystemTimeAsFileTime into the import table
    Rich header     counts every import and every object that was met, also what was dropped

The C files say which of their names are proven and which are chosen. They are placeholders (docs/cleanup/levers.md).

    cause of an unresolved symbol
    wrong name     we have the function or variable with another type or as a static, and the map of 2002 does not know this name
    no function    nobody has written it; where the original's LINK kept an equal function, the note names it
    no data        nobody has defined it
    library        a name of Windows, the runtime or a vendor's library
"""
from __future__ import annotations

import argparse
import re
import subprocess
from collections import Counter, defaultdict
from pathlib import Path

from homm4 import model
from homm4.build import debug_link, vendor
from homm4.census import libraries, loading
from homm4.compile import cc
from homm4.core import coff, image, placeholders, resources, tables, tsv, wine
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import MANIFEST, ROOT, SPEC, find_ci, sources, toolchain
from homm4.match.link_state import SOURCE

FOLDER = ROOT / image.path("build/link")
IMAGE = FOLDER / image.filename()
UNRESOLVED = FOLDER / "unresolved.tsv"
SCRIPT = ROOT / "src" / image.pin().get("sources", "game") / IMAGE.with_suffix(".rc").name
TOOLKIT = ROOT / "vendor/objective-toolkit/resources"
#: The C files of the game's project -> the unit in front of which the object stands, None behind the last one.
C_FILES = {"smart_heap_first": "abbreviate_number", "smart_heap": "sorted_clip_list",
           **dict.fromkeys(("gamespy_rest_1", "gamespy_rest_2", "gamespy_rest_3", "gamespy_rest_4", "gamespy_query", "gamespy_md5",
                            "gamespy_platform"))}
#: The object of the editor that left nothing in the program but its count in the Rich header.
UNTRACED = ROOT / "src/campaign_editor/untraced_object.cpp"
#: Seconds. LINK needs three minutes alone, and the machine is shared.
LIMIT = 1800
READ = ("src", "include", "vendor", str(MANIFEST.relative_to(ROOT)))       # what the compiler reads
OPTIONS = ("/NOLOGO", "/SUBSYSTEM:WINDOWS", "/INCREMENTAL:NO", "/OPT:REF", "/MACHINE:IX86")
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
    homes = {row["name"]: row["unit"] for file in ("shapes.tsv", "variables.tsv") for row in tables.rows(tables.SYMBOLS / file)}
    for row in tsv.read(model.OUTPUT):
        places.setdefault(row["name"], row)
        if row["kind"] == "function":
            kept[row["rva"]] = row["name"]
    rows = []
    for name, users in missing.items():
        place, match = places.get(name, {"rva": "-", "kind": "-"}), ENTITY.match(name)
        others = " ".join(sorted(ours[match[0]])) if match else ""
        if match is None or (not image.IS_GAME and ("SEC" in name or name.startswith("?sec_") or name.startswith("?g_sec_"))):
            cause = "library"
        elif others and name not in homes:
            cause = "wrong name"
        else:
            cause = "no data" if name[match.end():][:1] in "0123" else "no function"
        note = others or (kept.get(place["rva"]) if place["kind"] == "fold" else None) or "-"
        rows.append((cause, name, place["rva"], homes.get(name, "-"), " ".join(sorted(users)), note))
    return sorted(rows, key=lambda row: (CAUSES.index(row[0]), row[1]))


def script_files(script: Path, original: list[resources.Resource]) -> dict[Path, bytes]:
    """The binary inputs named by this script. Only the editor uses a res subfolder."""
    kinds = {"ICON": resources.GROUP_ICON, "CURSOR": resources.GROUP_CURSOR, "BITMAP": resources.BITMAP, "TYPELIB": "TYPELIB"}
    files = {}
    pattern = r'^(\d+) (ICON|CURSOR|BITMAP|TYPELIB) "((?:res\\\\)?[\w.-]+)"$'
    for number, statement, name in re.findall(pattern, script.read_text("latin-1"), re.M):
        key = kinds[statement], int(number)
        matches = [item for item in original if (item.kind, item.name) == key]
        if len(matches) != 1:
            raise SystemExit(f"[link] {script.name} needs one {statement} {number}, found {len(matches)}")
        item, = matches
        if statement == "BITMAP":
            data = resources.bitmap_file(item)
        elif statement == "TYPELIB":
            data = item.data
        else:
            data = resources.picture_file(original, item)
        files[Path(name.replace("\\\\", "/"))] = data
    return files


def compile_script() -> Path:
    """Run RC, then compare every compiled resource to the selected program."""
    folder, out, original = FOLDER / "rc", IMAGE.with_suffix(".res"), resources.of_image(Pe(VIEW))
    folder.mkdir(parents=True, exist_ok=True)
    (folder / SCRIPT.name).write_bytes(SCRIPT.read_bytes())
    tree = toolchain(SPEC["toolchain"]["default"])
    scripts, includes = [SCRIPT], [tree / "include"]
    if not image.IS_GAME:
        (folder / "resource.h").write_bytes(SCRIPT.with_name("resource.h").read_bytes())
        scripts.extend(TOOLKIT.glob("*.rc"))
        includes = [tree / "mfc/INCLUDE", *includes, TOOLKIT]
    for script in scripts:
        for name, data in script_files(script, original).items():
            (folder / name).parent.mkdir(exist_ok=True)
            (folder / name).write_bytes(data)
    out.unlink(missing_ok=True)
    code, said = wine.run([str(find_ci(tree / "bin", "rc.exe")), "/r", f"/fo{wine.windows(out)}", SCRIPT.name], cwd=folder,
                          outputs=[out], INCLUDE=";".join(map(wine.windows, includes)))
    if code:
        raise SystemExit(f"[link] {SCRIPT.name}:\n{said}")
    # GOG sorted the game's resources and added a manifest. The editor still has LINK's order.
    built = resources.of_script(out.read_bytes())
    if image.IS_GAME:
        original = [item for item in original if item.kind != resources.MANIFEST]
    if wrong := set(built) ^ set(original):
        raise SystemExit(f"[link] {SCRIPT.name} and the executable differ in " + ", ".join(sorted(map(str, wrong))))
    if len(built) != len(original) or (not image.IS_GAME and built != original):
        raise SystemExit(f"[link] {SCRIPT.name} differs from the executable in resource count or order")
    print(f"[link] {out.name} agrees with {len(built)} resources of {IMAGE.name}")
    return out


def compile_rest(source: Path) -> Path:
    """The object of a source that is no unit."""
    out = FOLDER / f"{source.stem}.obj"
    wine.gather()
    wine.tool("cl.exe", ["/c", "/O2", "/MT", "/DNDEBUG", f"/Fo{out.name}", wine.drive(source)], out)
    return out


def compile_c(name: str) -> str:
    """The object of one of C_FILES, with the flags of the game."""
    out = compile_rest(ROOT / f"src/game/{name}.c")
    placeholders.add(out, vendor.GAMESPY)
    return out.name


def objects(units: list[str]) -> list[str]:
    """The objects of the game on LINK's line: those of the units, and the C files where the original had them."""
    before = {unit: name for name, unit in C_FILES.items() if unit}
    return [*(file for unit in units for file in
              (*([compile_c(before[unit])] if unit in before else []), f"..\\objdiff\\base\\{unit}.obj")),
            *(compile_c(name) for name, unit in C_FILES.items() if unit is None)]


def editor_libraries(order: list[tables.Unit]) -> list[str]:
    """The editor links HTML Help and MFC. Its zlib and SmartHeap have their own flags and members, and SmartHeap's library for MFC
    stands in front of the other.

    The Rich header has the order: zlib's compiler, then the kinds of an import library and of an import, of which only WINMM's was
    met so early, then the objects without a compiler, which are HTML Help and SmartHeap, and then MFC. All other libraries come
    from the directives in stdafx.h and the headers that it includes.
    """
    files = []
    for name in ("zlib", "htmlhelp", "shmfc", "haw32m"):
        members = [unit.unit for unit in order if unit.lib == name]
        members.extend(unit for unit, start in tables.library_units(name).items() if start is None)
        files.append(name + ".lib")
        coff.archive(FOLDER / files[-1], [(unit + ".obj", (cc.BASE / f"{unit}.obj").read_bytes()) for unit in members])
    from homm4.build import stingray
    stingray.write(FOLDER)
    return [files[0], "winmm.lib", *files[1:]]


def prepare(force: bool) -> None:
    """Write all that LINK reads: the C objects, the resources, the libraries and the command."""
    order = [unit for unit in tables.link_order() if unit.unit in sources()]
    FOLDER.mkdir(parents=True, exist_ok=True)
    units = [unit.unit for unit in order if unit.lib == "-"]
    if image.IS_GAME:
        coff.archive(FOLDER / "zlib.lib", [(f"{unit.unit}.obj", (cc.BASE / f"{unit.unit}.obj").read_bytes())
                                           for unit in order if unit.lib == "zlib"])
        libraries = vendor.command(LIBRARIES, {"zlib", *vendor.libraries(FOLDER)})
        inputs = objects(units)
    else:
        libraries = editor_libraries(order)
        inputs = [*(f"..\\objdiff\\base\\{unit}.obj" for unit in units), compile_rest(UNTRACED).name]
    lines = [*OPTIONS, *(["/FORCE:UNRESOLVED"] if force else []), f"/OUT:{IMAGE.name}", f"/MAP:{IMAGE.stem}.map",
             *inputs, compile_script().name, *libraries]
    IMAGE.with_suffix(".rsp").write_text("\n".join(lines) + "\n")


def name_source(folder: Path, old: list[str]) -> None:
    """Write beside an image which commit has the source of its objects: the last one that changed what the compiler reads."""
    def git(*command: str) -> str:
        return subprocess.run(["git", *command, "--", *READ], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()

    (folder / SOURCE).write_text(git("log", "-1", "--abbrev=9", "--format=%h") + (" with changes" if git("status", "--porcelain", "-uno") else "")
                                 + (f" and {len(old)} older objects" if old else "") + "\n")


def run() -> tuple[int, str]:
    """Start LINK: its exit code and what it said."""
    tree = toolchain(SPEC["toolchain"]["default"])
    IMAGE.unlink(missing_ok=True)
    libraries = vendor.folders()
    return wine.run([str(find_ci(tree / "bin", "link.exe")), "@" + IMAGE.with_suffix(".rsp").name], cwd=FOLDER, outputs=[IMAGE],
                    clock=Pe(VIEW).stamp, limit=LIMIT, native=True, LIB=libraries)


def write_order() -> int:
    """library-order.tsv, by the model of LINK's search (chosen.py) and the inputs of the last link."""
    from homm4.build import chosen
    names = {Path(path).stem.lower(): Path(path).name for _, path in libraries.archives()}
    objects, shelves = chosen.command_line(FOLDER)
    seen, rows = set(), []
    for module, data in [*objects, *chosen.taken(objects, shelves)]:
        if data[:2] != b"\x4c\x01":
            continue
        object_, (library, _, member) = coff.Coff.parse(data, module), module.rpartition("/")
        once = {symbol.name for symbol in object_.symbols if symbol.storage == coff.EXTERNAL and symbol.section > 0
                and object_.sections[symbol.section - 1].once and object_.sections[symbol.section - 1].code}
        if library in names:
            rows.append((names[library], member if member.lower().endswith(".obj") else member + ".obj", " ".join(sorted(once & seen)) or "-"))
        seen |= once
    tsv.write(loading.TABLE, ["library", "member", "elsewhere"], rows,
              f"Written by `{image.command()} link --order` from the inputs of the last link. Do not edit.\n\n"
              "The objects of Visual C++'s libraries in the order in which LINK loads them, also those of which it drops all.\n"
              "`elsewhere`: functions that LINK leaves out here because an object in front has one of the same name.\n"
              "scripts/homm4/census/loading.py reads the original's code by it.")
    print(f"[link] wrote {loading.TABLE.relative_to(ROOT)}: {len(rows)} objects")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog=f"{image.command()} link", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--force", action="store_true", help="write the executable although symbols are missing")
    parser.add_argument("--debug", nargs="?", const="", metavar="FOLDER", help="link the debug objects, those that this checkout lacks from FOLDER")
    parser.add_argument("--exact", nargs="?", const="", metavar="KINDS", help="tell a copy of LINK the original's decisions")
    parser.add_argument("--write", action="store_true", help="renew the tables of the exact link")
    parser.add_argument("--order", action="store_true",
                        help="write the table of the library objects in the order in which the last link loaded them")
    parser.add_argument("--resources", action="store_true", help="compile and compare the selected resource script alone")
    args = parser.parse_args(argv)
    if args.order:
        return write_order()
    if args.resources:
        if args.debug is not None or args.exact is not None or args.write or args.force:
            parser.error("--resources is a separate step")
        compile_script()
        return 0
    if not image.IS_GAME and args.debug is not None:
        parser.error("--debug needs the game debug objects")
    if args.write and args.exact is None:
        parser.error("--write needs --exact")
    if args.exact is not None:
        from homm4.build import exact              # it reads the image of this link, by link_diff, which imports this module
        return exact.run(args.exact, args.write)
    if args.debug is not None:
        return debug_link.run(Path(args.debug) if args.debug else None)
    if absent := [unit for unit in sources() if not (cc.BASE / f"{unit}.obj").is_file()]:
        raise SystemExit(f"[link] {len(absent)} units were never compiled: {' '.join(absent[:12])}")
    if old := stale():
        print(f"[link] {len(old)} of {len(sources())} objects are older than their sources")
    prepare(args.force)
    name_source(FOLDER, old)
    code, text = run()
    IMAGE.with_suffix(".log").write_text(text + "\n")
    missing, other = defaultdict(set), []
    for line in text.splitlines():
        if match := MISSING.match(line.strip()):
            missing[match[2] or match[3]].add(match[1].removesuffix(".obj"))
        else:
            other.append(line)
    rows = causes(missing) if missing else []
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
