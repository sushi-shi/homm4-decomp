"""homm4.clean.build_files - the files of the source branch that follow from the tables of our own build.

    units.toml  link-order.tsv  link.py -->  src/CMakeLists.txt  src/game/CMakeLists.txt
    projects.py ------------------------->  src/heroes4.dsw  src/game/heroes4.dsp  src/zlib/zlib.dsp
    config/retail/*.tsv ----------------->  cmake/*.tsv
    the executable ---------------------->  cmake/pictures.tsv, the format of each picture without the picture
    stand-ins.tsv  relocs.tsv  names ---->  cmake/stand-ins/, where in the original they lie and what refers to what
    scripts/homm4/core ------------------>  tools/heroes4/

None of them holds a part of the original: SmartHeap and the pictures come out of the reader's own executable.
"""
from __future__ import annotations

import re
import struct
from collections import Counter
from pathlib import Path

from homm4.build import link, projects, vendor
from homm4.core import coff, resources, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import EDITS, VIEW
from homm4.core.project import ROOT, SPEC, includes, sources

WRITTEN = "Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost."
#: What the tools of the source branch take over from ours, and how the package is called there.
CORE, PACKAGE = ("coff", "import_library", "pe", "resources", "tsv"), "heroes4"
#: Two files of ours for what the vendors' libraries would supply (project/src/libraries).
OWN_LIBRARIES = ("smartheap.cpp", "miles.cpp")
ZLIB = "zlib"
OPTIONS_OF_LINK = [option.lower() for option in link.OPTIONS if option not in ("/NOLOGO", "/MACHINE:IX86")]


def table(header: list[str], rows: list[tuple], banner: str) -> bytes:
    lines = [f"# {line}".rstrip() for line in (WRITTEN + "\n" + banner).splitlines()]
    return ("\n".join([*lines, "\t".join(header), *("\t".join(map(str, row)) for row in rows)]) + "\n").encode()


# CMake

def linked() -> tuple[list[str], list[str]]:
    """The units of the game and those of zlib, in the order of the link."""
    order = [unit for unit in tables.link_order() if unit.unit in sources()]
    return [unit.unit for unit in order if unit.lib != ZLIB], [unit.unit for unit in order if unit.lib == ZLIB]


def compile_calls(target: str, units: list[str], folder: Path) -> list[str]:
    """heroes4_compile() for all sources with the usual flags, then once more for those with others."""
    flags = {unit: tuple(flag for flag in sources()[unit].flags if flag not in ("/nologo", "/c") and not flag.startswith("/Fp"))
             for unit in units}
    name = {unit: Path(projects.os.path.relpath(sources()[unit].path, folder)).as_posix() for unit in units}
    usual = Counter(flags.values()).most_common(1)[0][0]
    lines = [f"heroes4_compile({target} FLAGS {' '.join(usual)}", "  SOURCES", *(f"    {name[unit]}" for unit in units), ")"]
    for other in sorted(set(flags.values()) - {usual}):
        lines += ["", f"heroes4_compile({target} FLAGS {' '.join(other)}", "  SOURCES",
                  *(f"    {name[unit]}" for unit in units if flags[unit] == other), ")"]
    return lines


def cmake() -> dict[str, bytes]:
    game, zlib = linked()
    folders = (path.relative_to(ROOT) for path in includes())
    top = [f"# {WRITTEN}", "", "set(HEROES4_INCLUDES", *(f'  "${{PROJECT_SOURCE_DIR}}/{folder}"' for folder in folders), ")", "",
           "# zlib 1.1.3. The original was compiled with Service Pack 3, the game with Service Pack 5.",
           "add_library(zlib STATIC)", *compile_calls("zlib", zlib, ROOT / "src"), "heroes4_compiler(zlib HOMM4_MSVC_SP3_DIR)", "",
           "add_subdirectory(game)", ""]
    libraries = [ZLIB if name == ZLIB else f"{name}.lib" for name in link.LIBRARIES]
    own = [ROOT / f"src/game/{name}.c" for name in link.DATA_ONLY]
    lines = [f"# {WRITTEN}", "", "# The sources in the order in which the original was linked.", "add_executable(Heroes4)",
             *compile_calls("Heroes4", game, projects.PROJECT.parent), "",
             "# SmartHeap and a part of the Miles Sound System are not free. The usual build has two small files for them; the exact one",
             "# takes both out of your heroes4.exe, and links the data of a library whose functions the game never calls.",
             "if(HOMM4_EXACT)",
             "  heroes4_compile(Heroes4 FLAGS /O2 /MT /DNDEBUG", "    SOURCES " + " ".join(path.name for path in own), "  )",
             "else()",
             "  heroes4_compile(Heroes4 FLAGS /O2 /MT /DNDEBUG",
             "    SOURCES " + " ".join(f"../libraries/{name}" for name in OWN_LIBRARIES), "  )",
             "endif()", "",
             "heroes4_resources(Heroes4 heroes4.rc)", "heroes4_link(Heroes4",
             "  OPTIONS " + " ".join(OPTIONS_OF_LINK), "  LIBRARIES", *(f"    {name}" for name in libraries), ")", ""]
    return {"src/CMakeLists.txt": "\n".join(top).encode(), "src/game/CMakeLists.txt": "\n".join(lines).encode()}


# Visual C++ 6

def source_block(name: str, settings: list[str]) -> str:
    return "\r\n".join(["# Begin Source File", "", f"SOURCE={name}", *(["", *settings] if settings else []), "# End Source File", ""])


def workspace() -> dict[str, bytes]:
    """The project of `homm4 projects`, without what only our checkout has, and one for zlib, which `homm4 link` supplies there."""
    game = projects.project()
    banner = "\r\n".join(projects.COMMENT)
    folder = projects.there(link.FOLDER)
    for text in (banner, folder, "zlib.lib ", "haw32m.lib ", '/l 0x409 /d "NDEBUG"', "# End Group\r\n# Begin Group \"Header Files\""):
        if text not in game:
            raise SystemExit(f"[clean] projects.py writes no {text!r} any more")
    game = game.replace(banner, f"# {WRITTEN}").replace(folder, r"..\..\retail").replace("zlib.lib ", "").replace("haw32m.lib ", "")
    game = re.sub(r"/l 0x409 (?=/d)", lambda found: found[0] + r'/i "..\..\retail" ', game)
    game = game.replace(source_block(projects.source_line(ROOT / "include/game/va.h")[7:], []), "")
    without = ["# SUBTRACT CPP /YX /Yc /Yu"]
    own = "".join(source_block(rf"..\libraries\{name}", without) for name in OWN_LIBRARIES)
    game = game.replace("# End Group\r\n# Begin Group \"Header Files\"", own + "# End Group\r\n# Begin Group \"Header Files\"", 1)
    line, empty = "#" * 79, ["{{{", "}}}", ""]
    needs = ["Package=<4>", "{{{", "    Begin Project Dependency", "    Project_Dep_Name zlib", "    End Project Dependency", "}}}", ""]
    both = "\r\n".join([
        "Microsoft Developer Studio Workspace File, Format Version 6.00", "# WARNING: DO NOT EDIT OR DELETE THIS WORKSPACE FILE!",
        f"# {WRITTEN}", "", line, "", 'Project: "heroes4"=.\\game\\heroes4.dsp - Package Owner=<4>', "", "Package=<5>", *empty, *needs, line,
        "", 'Project: "zlib"=.\\zlib\\zlib.dsp - Package Owner=<4>', "", "Package=<5>", *empty, "Package=<4>", *empty, line, "",
        "Global:", "", "Package=<5>", *empty, "Package=<3>", *empty, line, "", ""])
    return {"src/heroes4.dsw": both.encode(), "src/game/heroes4.dsp": game.encode("latin-1"), "src/zlib/zlib.dsp": zlib_project().encode()}


def zlib_project() -> str:
    release, debug = "zlib - Win32 Release", "zlib - Win32 Debug"
    kind = '"Win32 (x86) Static Library"'

    def settings(folder: str, define: str, flags: str) -> list[str]:
        lines = []
        for base in ("BASE ", ""):
            lines += [f"# PROP {base}Use_MFC 0", f"# PROP {base}Use_Debug_Libraries {int(define == '_DEBUG')}",
                      f'# PROP {base}Output_Dir "{folder}"', f'# PROP {base}Intermediate_Dir "{folder}"', f'# PROP {base}Target_Dir ""']
        for tool, text in (("CPP", flags), ("LIB32", "/nologo")):
            lines += [f"# ADD BASE {tool} {text}", f"# ADD {tool} {text}"]
        return lines

    units = linked()[1]
    flags, = {sources()[unit].flags for unit in units}
    plain = " ".join(flag for flag in flags if flag not in ("/c", "/TC"))
    lines = ['# Microsoft Developer Studio Project File - Name="zlib" - Package Owner=<4>',
             "# Microsoft Developer Studio Generated Build File, Format Version 6.00", "# ** DO NOT EDIT **", "", f"# {WRITTEN}", "",
             f"# TARGTYPE {kind} 0x0104", "", f"CFG={debug}", "!MESSAGE Possible choices for configuration are:", "!MESSAGE ",
             f'!MESSAGE "{release}" (based on {kind})', f'!MESSAGE "{debug}" (based on {kind})', "!MESSAGE ", "",
             "# Begin Project", "# PROP AllowPerConfigDependencies 0", '# PROP Scc_ProjName ""', '# PROP Scc_LocalPath ""', "CPP=cl.exe",
             "RSC=rc.exe", "LIB32=link.exe -lib", "",
             f'!IF  "$(CFG)" == "{release}"', "", *settings("Release", "NDEBUG", f"{plain} /c"), "",
             f'!ELSEIF  "$(CFG)" == "{debug}"', "",
             *settings("Debug", "_DEBUG", plain.replace("/O2", "/Od").replace("/MT", "/MTd") + " /c"), "", "!ENDIF ", "",
             "# Begin Target", "", f'# Name "{release}"', f'# Name "{debug}"']
    for unit in units:
        name = projects.os.path.relpath(sources()[unit].path, ROOT / "src/zlib").replace("/", "\\")
        lines += ["# Begin Source File", "", f"SOURCE={name}", "# End Source File"]
    return "\r\n".join([*lines, "# End Target", "# End Project", ""])


# Tables

def retail_tables() -> dict[str, bytes]:
    imports = tsv.read(vendor.IMPORTS)
    edits = tsv.read(EDITS)
    clocks = [(f"{row['unit']}.cpp", row["second"]) for row in tsv.read(ROOT / "config/retail/source-times.tsv")]
    return {
        "cmake/vendor-imports.tsv": table(list(imports[0]), [tuple(row.values()) for row in imports],
            "What the game takes from the DLLs of Bink and Miles. tools/retail_inputs.py makes their import libraries of it.\n"
            "hint: the place of the name in the DLL. compiler: the LIB that made the original's library."),
        "cmake/post-link-edits.tsv": table(list(edits[0]), [tuple(row.values()) for row in edits],
            "What was changed in GOG's heroes4.exe after the linker had written it. docs/exact-build.md explains the kinds.\n"
            "retail: the bytes in GOG's file. link: what the linker wrote there."),
        "cmake/build-times.tsv": table(["file", "second"], [*clocks, ("heroes4.exe", Pe(VIEW).stamp)],
            "When the original was compiled and linked, in seconds since 1970. The compiler makes names from the time where a source has an\n"
            "unnamed namespace, so those sources need theirs. All others take the midnight before, 1040688000.")}


def pictures() -> bytes:
    """What the placeholders look like: the script's files, with the sizes of the original's pictures."""
    original, rows = resources.of_image(Pe(VIEW)), []
    for name, statement, file in re.findall(r'^(\d+) (ICON|CURSOR) "(.+)"$', link.SCRIPT.read_text(), re.M):
        kind = resources.GROUP_ICON if statement == "ICON" else resources.GROUP_CURSOR
        group = next(resource for resource in original if (resource.kind, resource.name) == (kind, int(name)))
        data = resources.picture_file(original, group)
        for index in range(struct.unpack_from("<4xH", data)[0]):
            _, _, _, x, y, _, at = struct.unpack_from("<BBHHHII", data, 6 + 16 * index)
            _, width, height, _, bits = struct.unpack_from("<IiiHH", data, at)
            rows.append((file, statement.lower(), width, height // 2, bits, *((x, y) if statement == "CURSOR" else ("-", "-"))))
    return table(["file", "kind", "width", "height", "bits", "hot_x", "hot_y"], rows,
                 "The pictures that src/game/heroes4.rc names. Without your heroes4.exe tools/retail_inputs.py makes grey ones of this size.")


def lines(moved: list[tuple[str, int, str]]) -> bytes:
    return table(["file", "line", "insert"], moved,
                 "What the exact build puts in front of a line of its copy of a file: empty lines, or the include of va.h. The compiler gives the\n"
                 "same code without them, but some functions in another order. It needs one byte for the number of a line up to 127 and three from\n"
                 "128 on, and names of macros take memory. The source that this one was made from has more comments, and va.h.")


def stand_ins() -> dict[str, bytes]:
    """How to cut SmartHeap and one object of Miles out of an executable: the objects of vendor.py without their bytes."""
    rows_of, sections, symbols, fixups = {}, [], [], []
    for row in tsv.read(vendor.STAND_INS):
        rows_of.setdefault(row["library"], []).append(row)
    names = {row["name"]: f"__imp_{row['symbol']}" for row in tsv.read(vendor.IMPORTS)}
    for library, rows in rows_of.items():
        object_ = coff.Coff.parse(vendor.stand_in(rows, names), library)
        starts = [row["start"] for row in rows if row["section"] != "common"]
        number = {symbol: at for at, symbol in enumerate(object_.symbols)}
        symbols += [(library, symbol.name, symbol.value, symbol.section, symbol.type, symbol.storage, len(symbol.aux) // 18)
                    for symbol in object_.symbols]
        for at, (section, start) in enumerate(zip(object_.sections, starts, strict=True), 1):
            sections.append((library, section.name, f"{section.flags:#x}", start, section.size))
            fixups += [(library, at, fixup.offset, number[fixup.symbol], fixup.kind, struct.unpack_from("<I", section.data, fixup.offset)[0])
                       for fixup in section.relocations]
    return {
        "cmake/stand-ins/sections.tsv": table(["library", "name", "flags", "start", "size"], sections,
            "The parts of heroes4.exe that the exact build cuts out, since neither their source nor their library is free: SmartHeap\n"
            "(haw32m) and one function of Miles (mss32). tools/retail_inputs.py makes an object of each. start: relative to the image."),
        "cmake/stand-ins/symbols.tsv": table(["library", "name", "value", "section", "type", "storage", "aux"], symbols,
            "The names in these objects, as the COFF format has them."),
        "cmake/stand-ins/fixups.tsv": table(["library", "section", "offset", "symbol", "kind", "value"], fixups,
            "Where the cut out parts refer to something: the number of its line in symbols.tsv, from 0 for each library, and what to add.")}


# Tools

def tools() -> dict[str, bytes]:
    found = {}
    for name in CORE:
        text = (ROOT / f"scripts/homm4/core/{name}.py").read_text()
        found[f"tools/{PACKAGE}/{name}.py"] = text.replace("homm4.core", PACKAGE).encode()
    retail = SPEC["inputs"]["retail"]
    known = {key: retail[key] for key in ("size", "sha256", "resources_sha256")}
    text = (f'"""{PACKAGE}.project - the original that this source belongs to. {WRITTEN}"""\n'
            "from pathlib import Path\n\nROOT = Path(__file__).resolve().parents[2]\n"
            f"#: heroes4.exe of the English Complete 3.0 of GOG; `resources_sha256` is that of the linker's own .rsrc.\nSPEC = {{'inputs': {{'retail': {known!r}}}}}\n"
            "#: What dropped functions of a missing library called: the exact build names them, so that the linker takes the same objects.\n"
            f"CALLED = {link.CALLED!r}\n"
            f"SECTIONS_CUT_OUT = {dict(vendor.cut_out())!r}\n")
    return found | {f"tools/{PACKAGE}/project.py": text.encode(), f"tools/{PACKAGE}/__init__.py": b""}


def filled(text: str) -> str:
    """A file of project/ with the addresses and checksums of the toolchain: `@SP5_URL@`, `@SP5_SHA256@`."""
    media = {name: SPEC["toolchain"]["media"][key] for name, key in
             {"SP5": "vc6-sp5", "SP3": "vc6-sp3", "DIRECTX": "directx", "MSVCRT": "runtime"}.items()}
    return re.sub(r"@([A-Z0-9]+)_(URL|SHA256)@", lambda place: media[place[1]][place[2].lower()], text)


def files(moved: list[tuple[str, int, str]]) -> dict[str, bytes]:
    return {**cmake(), **workspace(), **retail_tables(), "cmake/exact-lines.tsv": lines(moved), "cmake/pictures.tsv": pictures(), **stand_ins(), **tools()}
