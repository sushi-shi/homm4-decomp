"""homm4.clean.build_files - the files of the source branch that follow from the tables of our own build.

    units.toml  link-order.tsv  link.py -->  src/CMakeLists.txt  src/game/CMakeLists.txt
    projects.py ------------------------->  src/heroes4.dsw  src/game/heroes4.dsp, and a project for each library
    config/retail/*.tsv ----------------->  cmake/*.tsv
    the executable ---------------------->  cmake/pictures.tsv, the format of each picture without the picture
    gamespy.tsv ------------------------->  cmake/gamespy.tsv
    config/exact/*.tsv ------------------>  cmake/exact-link/, what the exact link tells the linker, and
                                            cmake/names-in-front.tsv, what the exact build tells the compiler
    scripts/homm4/core ------------------>  tools/heroes4/

These are the game's; homm4.clean.editor writes those of the campaign editor, with the functions of this file. None of them holds a part of the original: the pictures come out of the reader's own executable.
"""
from __future__ import annotations

import re
import struct
from collections import Counter
from pathlib import Path

from homm4.build import link, projects, vendor
from homm4.compile import cc
from homm4.core import exact_link, image, names_in_front, resources, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import EDITS, VIEW
from homm4.core.project import ROOT, SPEC, includes, sources

WRITTEN = "Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost."
#: What the tools of the source branch take over from ours, and how the package is called there.
CORE, PACKAGE = ("coff", "cut", "exact_link", "fetched", "names_in_front", "pe", "placeholders", "resources", "tsv"), "heroes4"
#: The tables of `homm4 link --exact`, and where the source branch has those of the game.
EXACT, EXACT_THERE = ROOT / image.path("config/exact"), "cmake/exact-link"
ZLIB, SMARTHEAP, MILES = "zlib", "haw32m", "mss32"
#: The flags of link.compile_c.
C_FLAGS = ("/O2", "/MT", "/DNDEBUG")
OPTIONS_OF_LINK = [option.lower() for option in link.OPTIONS if option not in ("/NOLOGO", "/MACHINE:IX86")]


def table(header: list[str], rows: list[tuple], banner: str) -> bytes:
    lines = [f"# {line}".rstrip() for line in (WRITTEN + "\n" + banner).splitlines()]
    return ("\n".join([*lines, "\t".join(header), *("\t".join(map(str, row)) for row in rows)]) + "\n").encode()


# CMake

def linked() -> tuple[list[str], list[str]]:
    """The units of the game, with the C files of link.py at their places, and the units of zlib, in the order of the link."""
    order = [unit for unit in tables.link_order() if unit.unit in sources()]
    before = {unit: f"{name}.c" for name, unit in link.C_FILES.items() if unit}
    game = [name for unit in order if unit.lib == "-" for name in (before.get(unit.unit), unit.unit) if name]
    return [*game, *(f"{name}.c" for name, unit in link.C_FILES.items() if unit is None)], [unit.unit for unit in order if unit.lib == ZLIB]


def compile_calls(target: str, names: list[str], folder: Path) -> list[str]:
    """heroes4_compile() for all sources with the usual flags, then once more for those with others. A name with an ending is a file of
    `folder` that is no unit. CMake compiles a file once for a target, so a second unit of the same file is told by heroes4_again()."""
    flags, file, again, times = {}, {}, [], Counter(sources()[name].path for name in names if name in sources())
    for name in names:
        unit = sources().get(name)
        file[name] = Path(projects.os.path.relpath(unit.path, folder)).as_posix() if unit else name
        if unit and times[unit.path] > 1 and unit.path.stem != name:
            again.append(f"heroes4_again({name} {file[name]})")
            file[name] = f"${{CMAKE_CURRENT_BINARY_DIR}}/again/{name}{unit.path.suffix}"
        flags[name] = tuple(flag for flag in unit.flags if flag not in ("/nologo", "/c") and not flag.startswith("/Fp")) if unit else C_FLAGS
    usual = Counter(flags.values()).most_common(1)[0][0]
    lines = [*again, f"heroes4_compile({target} FLAGS {' '.join(usual)}", "  SOURCES", *(f"    {file[name]}" for name in names), ")"]
    for other in sorted(set(flags.values()) - {usual}):
        lines += ["", f"heroes4_compile({target} FLAGS {' '.join(other)}", "  SOURCES",
                  *(f"    {file[name]}" for name in names if flags[name] == other), ")"]
    return lines


def cmake() -> dict[str, bytes]:
    game, zlib = linked()
    product, build = tables.signature(MILES)            # of the compiler that signed the object of Miles: that of the Processor Pack
    folders = (path.relative_to(ROOT) for path in includes())
    top = [f"# {WRITTEN}", "", "set(HEROES4_INCLUDES", *(f'  "${{PROJECT_SOURCE_DIR}}/{folder}"' for folder in folders), ")", "",
           "# zlib 1.1.3. The original was compiled with Service Pack 3, the game with Service Pack 5.",
           "add_library(zlib STATIC)", *compile_calls("zlib", zlib, ROOT / "src"), "heroes4_compiler(zlib HOMM4_MSVC_SP3_DIR msvc6-sp3)", "",
           "# SmartHeap 6.01, the memory manager. The game's makers got it compiled, by Visual C++ 5.0.",
           f"add_library({SMARTHEAP} STATIC)", *compile_calls(SMARTHEAP, list(tables.library_units(SMARTHEAP)), ROOT / "src"),
           f"heroes4_compiler({SMARTHEAP} HOMM4_MSVC5_DIR msvc5.0-rtm)", "",
           "# The one function of the Miles Sound System that is not in its DLL. It stands in mss32.lib, behind the imports.",
           f"add_library({MILES} OBJECT)", *compile_calls(MILES, list(tables.library_units(MILES)), ROOT / "src"),
           f"heroes4_sign({MILES} {product} {build})", "",
           "add_subdirectory(game)", ""]
    libraries = [name if name in (ZLIB, SMARTHEAP) else f"{name}.lib" for name in link.LIBRARIES]
    lines = [f"# {WRITTEN}", "",
             "# Only the exact build has these: they stand for what the linker met of the GameSpy library.",
             "heroes4_exact_only(", *(f"  {name}.c" for name in link.C_FILES), ")", "",
             "# The sources in the order in which the original was linked.", "add_executable(Heroes4)",
             *compile_calls("Heroes4", game, projects.PROJECT.parent), "",
             "heroes4_resources(Heroes4 heroes4.rc)", "heroes4_link(Heroes4",
             "  OPTIONS " + " ".join(OPTIONS_OF_LINK), "  LIBRARIES", *(f"    {name}" for name in libraries), ")", ""]
    return {"src/CMakeLists.txt": "\n".join(top).encode(), "src/game/CMakeLists.txt": "\n".join(lines).encode()}


# Visual C++ 6

def source_block(name: str, settings: list[str]) -> str:
    return "\r\n".join(["# Begin Source File", "", f"SOURCE={name}", *(["", *settings] if settings else []), "# End Source File", ""])


def library_project(name: str, kind: tuple[str, str], files: list[str], flags: str, linker: list[str]) -> str:
    """The project of a library: `flags` are those of the compiler, `linker` the settings of LINK or LIB."""
    release, debug = f"{name} - Win32 Release", f"{name} - Win32 Debug"
    kind_name = f'"{kind[0]}"'

    def settings(folder: str, define: str, compiler: str) -> list[str]:
        lines = []
        for base in ("BASE ", ""):
            lines += [f"# PROP {base}Use_MFC 0", f"# PROP {base}Use_Debug_Libraries {int(define == '_DEBUG')}",
                      f'# PROP {base}Output_Dir "{folder}"', f'# PROP {base}Intermediate_Dir "{folder}"', f'# PROP {base}Target_Dir ""']
        return [*lines, *(f"# ADD {base}{text}" for text in (f"CPP {compiler}", *linker) for base in ("BASE ", ""))]

    folder = f"{name}_Release" if linker[0].startswith("LINK32") else "Release"
    lines = [f'# Microsoft Developer Studio Project File - Name="{name}" - Package Owner=<4>',
             "# Microsoft Developer Studio Generated Build File, Format Version 6.00", "# ** DO NOT EDIT **", "", f"# {WRITTEN}", "",
             f"# TARGTYPE {kind_name} {kind[1]}", "", f"CFG={debug}", "!MESSAGE Possible choices for configuration are:", "!MESSAGE ",
             f'!MESSAGE "{release}" (based on {kind_name})', f'!MESSAGE "{debug}" (based on {kind_name})', "!MESSAGE ", "",
             "# Begin Project", "# PROP AllowPerConfigDependencies 0", '# PROP Scc_ProjName ""', '# PROP Scc_LocalPath ""', "CPP=cl.exe",
             "RSC=rc.exe", *(["MTL=midl.exe", "LINK32=link.exe"] if linker[0].startswith("LINK32") else ["LIB32=link.exe -lib"]), "",
             f'!IF  "$(CFG)" == "{release}"', "", *settings(folder, "NDEBUG", f"{flags} /c"), "",
             f'!ELSEIF  "$(CFG)" == "{debug}"', "",
             *settings(folder.replace("Release", "Debug"), "_DEBUG", flags.replace("/O2", "/Od").replace("/MT", "/MTd") + " /c"), "", "!ENDIF ", "",
             "# Begin Target", "", f'# Name "{release}"', f'# Name "{debug}"',
             *(line for file in files for line in ("# Begin Source File", "", f"SOURCE={file}", "# End Source File"))]
    return "\r\n".join([*lines, "# End Target", "# End Project", ""])


def folder_of(units: list[str]) -> str:
    """The one folder in which the sources of a library stand."""
    folder, = {str(sources()[unit].path.parent.relative_to(ROOT)) for unit in units}
    return folder


def static_project(name: str, units: list[str], folder: str) -> str:
    flags, = {sources()[unit].flags for unit in units}
    files = [projects.os.path.relpath(sources()[unit].path, ROOT / folder).replace("/", "\\") for unit in units]
    files = [file if "\\" in file else f".\\{file}" for file in files]
    return library_project(name, ("Win32 (x86) Static Library", "0x0104"), files,
                           " ".join(flag for flag in flags if flag not in ("/c", "/TC")), ["LIB32 /nologo"])


def import_project(dll: str) -> str:
    """The DLL that nobody uses: LINK writes the import library beside it, into the folder where the game's project looks."""
    stem = dll.partition(".")[0]
    names = [rf'/def:".\{stem}.def"'] if vendor.EXPORTS[stem].with_suffix(".def").exists() else []
    linker = ["/nologo", "/dll", "/noentry", "/link50compat", "/machine:I386", *names, rf'/out:"..\..\retail\{dll}"',
              rf'/implib:"..\..\retail\{stem}.lib"']
    return library_project(stem, ("Win32 (x86) Dynamic-Link Library", "0x0102"), [f".\\{stem}.c"], "/nologo /Zl",
                           ["LINK32 " + " ".join(linker)])


def workspace() -> dict[str, bytes]:
    """The project of `homm4 projects`, without what only our checkout has, and one for each library, which `homm4 link` supplies there."""
    game = projects.project()
    banner = "\r\n".join(projects.COMMENT)
    folder = projects.there(link.FOLDER)
    headers = "# End Group\r\n# Begin Group \"Header Files\""
    stems = [dll.partition(".")[0] for dll in vendor.DLLS]
    for text in (banner, folder, "zlib.lib ", "haw32m.lib ", '/l 0x409 /d "NDEBUG"', headers):
        if text not in game:
            raise SystemExit(f"[clean] projects.py writes no {text!r} any more")
    game = game.replace(banner, f"# {WRITTEN}").replace(folder, r"..\..\retail")
    # Developer Studio links the library of each project that the game depends on by itself.
    for name in (ZLIB, SMARTHEAP, *stems):
        game = game.replace(f"{name}.lib ", "")
    game = re.sub(r"/l 0x409 (?=/d)", lambda found: found[0] + r'/i "..\..\retail" ', game)
    game = game.replace(source_block(projects.source_line(ROOT / "include/game/va.h")[7:], []), "")
    own = "".join(source_block(projects.source_line(sources()[unit].path)[7:], ["# SUBTRACT CPP /YX /Yc /Yu"]) for unit in tables.library_units(MILES))
    game = game.replace(headers, own + headers, 1)
    line, empty = "#" * 79, ["{{{", "}}}", ""]
    needs = [text for name in (ZLIB, SMARTHEAP, *stems) for text in ("    Begin Project Dependency", f"    Project_Dep_Name {name}", "    End Project Dependency")]
    # A library's project stands beside its sources.
    folders = {ZLIB: folder_of(linked()[1]), SMARTHEAP: folder_of(list(tables.library_units(SMARTHEAP))),
               **{stem: str(vendor.EXPORTS[stem].parent.relative_to(ROOT)) for stem in stems}}
    places = {"heroes4": r".\game\heroes4.dsp", **{name: f"../{there}/{name}.dsp".replace("/", "\\") for name, there in folders.items()}}
    both = ["Microsoft Developer Studio Workspace File, Format Version 6.00", "# WARNING: DO NOT EDIT OR DELETE THIS WORKSPACE FILE!",
            f"# {WRITTEN}", ""]
    for name, place in places.items():
        both += [line, "", f'Project: "{name}"={place} - Package Owner=<4>', "", "Package=<5>", *empty, "Package=<4>", "{{{",
                 *(needs if name == "heroes4" else []), "}}}", ""]
    both += [line, "", "Global:", "", "Package=<5>", *empty, "Package=<3>", *empty, line, "", ""]
    return {"src/heroes4.dsw": "\r\n".join(both).encode(), "src/game/heroes4.dsp": game.encode("latin-1"),
            f"{folders[ZLIB]}/{ZLIB}.dsp": static_project(ZLIB, linked()[1], folders[ZLIB]).encode(),
            f"{folders[SMARTHEAP]}/{SMARTHEAP}.dsp": static_project(SMARTHEAP, list(tables.library_units(SMARTHEAP)), folders[SMARTHEAP]).encode(),
            **{f"{folders[dll.partition('.')[0]]}/{dll.partition('.')[0]}.dsp": import_project(dll).encode() for dll in vendor.DLLS}}


# Tables

def retail_tables() -> dict[str, bytes]:
    edits, dropped = tsv.read(EDITS), tsv.read(vendor.GAMESPY)
    clocks = [(f"{row['unit']}.cpp", row["second"]) for row in tsv.read(ROOT / "config/retail/source-times.tsv")]
    return {
        "cmake/post-link-edits.tsv": table(list(edits[0]), [tuple(row.values()) for row in edits],
            "What was changed in GOG's heroes4.exe after the linker had written it. docs/exact-build.md explains the kinds.\n"
            "retail: the bytes in GOG's file. link: what the linker wrote there."),
        "cmake/build-times.tsv": table(["file", "second"], [*clocks, ("heroes4.exe", Pe(VIEW).stamp), *vendor.DLLS.items()],
            "When the original was compiled and linked, in seconds since 1970. The compiler makes names from the time where a source has an\n"
            "unnamed namespace, so those sources need theirs. All others take the midnight before, 1040688000. The two DLLs have the time\n"
            "when their makers linked them, which the linker writes into their import libraries."),
        "cmake/gamespy.tsv": table(list(dropped[0]), [tuple(row.values()) for row in dropped],
            "Functions of three C files of the GameSpy library that the linker dropped, and that we do not have. The exact build puts them\n"
            "without code behind the data of gamespy_query.c, gamespy_md5.c and gamespy_platform.c: tools/heroes4/placeholders.py. Until the\n"
            "linker drops them again they stand in the list from which it chooses among equal functions, and it loads what they name.\n"
            "length and relocs, the number of the relocations: measured on the published library, compiled with this compiler.")}


def exact_tables(there: str = EXACT_THERE) -> dict[str, bytes]:
    """What the exact link tells the linker: our tables with the columns that the link reads. The places in the original stay
    here, except where the place is the number that the link writes. An image has the last three only if it needs them."""
    def rows(name: str, *columns: str) -> list[tuple[str, ...]]:
        return [tuple(row[column] for column in columns) for row in tsv.read(EXACT / name)]

    about = "docs/exact-build.md says what the exact link does with it. unit: the source file without its ending"
    found = {
        f"{there}/{exact_link.FOLD}": table(["unit", "name"], sorted(rows(exact_link.FOLD, "unit", "name")),
            "Of several functions with the same code the linker keeps one. These are the ones that the original kept, where the linker\n"
            f"by itself would keep another copy. {about};\n"
            "`libcmt/x` is the object x of the compiler's own library. name: the function as the compiler writes it."),
        f"{there}/{exact_link.CHECKSUMS}": table(["rva", "unit", "name"], rows(exact_link.CHECKSUMS, "rva", "unit", "name"),
            "Small functions that correct `this` and jump on. The linker makes one of equal ones only if the compiler gave them the same\n"
            "checksum, and for these the compiler's checksum depends on the function behind them. Here those with the same number become\n"
            f"one, as in the original. {about}.\n"
            "rva: the number, which is the place of the function in the original."),
        f"{there}/{exact_link.ORDER}": table(["unit", "section", "name", "last", "behind"],
                                                   rows(exact_link.ORDER, "unit", "section", "name", "last", "behind"),
            "What stands at another place inside its object than in the original. A row moves a block: what the compiler wrote from `name`\n"
            "through `last` (empty: `name` alone) goes behind `behind`, or to the front for `-`. The rows of a unit are done one after the\n"
            f"other. {about}.\n"
            "section: `.text` for functions, the others are data.")}
    if (EXACT / exact_link.TURNS).is_file():
        found[f"{there}/{exact_link.TURNS}"] = table(["unit", "name"], rows(exact_link.TURNS, "unit", "name"),
            "Functions with the same code that lead to other such functions. The linker makes one of them or not by their order in its list.\n"
            f"These stand in front of all others of their length, in this order. {about}.")
    if (EXACT / exact_link.VARIABLES).is_file():
        found[f"{there}/{exact_link.VARIABLES}"] = table(["unit", "section", "name", "place", "was"],
                                                         rows(exact_link.VARIABLES, "unit", "section", "name", "place", "was"),
            "Variables without a value of their own, which have no byte in the program's file. The compiler sorts those of a file by their\n"
            f"names, and these stand elsewhere in the original. {about}.\n"
            "section: `.bss` for the variables of the file itself, where place is the offset and `-` stands for all of them, with their\n"
            "length. `common` for those that the linker places behind all objects, where place is the number among those of the object.\n"
            "was: the same in the object as the compiler writes it.")
    if (EXACT / exact_link.MARKS).is_file():
        found[f"{there}/{exact_link.MARKS}"] = table(["unit", "name", "original"], rows(exact_link.MARKS, "unit", "name", "original"),
            "Type information of classes that have the same base twice. In one object the compiler calls at most one such class ambiguous,\n"
            "and which one depends on where its memory lay. These are the classes that it marks otherwise than the original has them.\n"
            f"{about}.\n"
            "original: the value there, 5 with the mark and 1 without. This is the one table that changes data of an object: one number in\n"
            "the copy that the linker reads.")
    return found


def in_front(there: str = "cmake") -> dict[str, bytes]:
    """What the exact build tells the compiler of the selected program."""
    rows = [tuple(row[column] for column in ("unit", "names", "turns")) for row in tsv.read(cc.IN_FRONT)] if cc.IN_FRONT.is_file() else []
    return {f"{there}/{names_in_front.TABLE}": table(["unit", "names", "turns"], rows,
        "The exact build compiles these sources with a copy of the compiler that counts so many names more in front of them, since a few\n"
        "functions depend on that count: docs/exact-build.md. No name is declared for it. unit: the source file without its ending.\n"
        "turns: the functions that are not the original's without it, as in the usual build.")}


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
                 "same code without them, but in another order. It needs one byte for the number of a line up to 127 and three from 128 on, and\n"
                 "one file more moves two functions. The source that this one was made from has more comments, and va.h in its precompiled header."
                 + ("" if moved else "\nNo file needs it at present: the objects are the same without."))


# Tools

def tools() -> dict[str, bytes]:
    found = {}
    for name in CORE:
        text = (ROOT / f"scripts/homm4/core/{name}.py").read_text()
        found[f"tools/{PACKAGE}/{name}.py"] = text.replace("homm4.core", PACKAGE).encode()
    pins = image.pins()
    known = {"retail": {key: pins[image.GAME][key] for key in ("size", "sha256", "resources_sha256")},
             "editor": {key: pins["editor"][key] for key in ("size", "sha256", "headers")}}
    text = (f'"""{PACKAGE}.project - the two originals that this source belongs to. {WRITTEN}"""\n'
            "from pathlib import Path\n\nROOT = Path(__file__).resolve().parents[2]\n"
            "#: heroes4.exe and campaign_editor.exe of the English Complete 3.0 of GOG; `resources_sha256` is that of the linker's own .rsrc.\n"
            "#: `headers` are those of others that the editor's sources read, and where they are public ({PACKAGE}.fetched).\n"
            "SPEC = {'inputs': {\n" + "".join(f"    {key!r}: {row!r},\n" for key, row in known.items()) + "}}\n")
    return found | {f"tools/{PACKAGE}/project.py": text.encode(), f"tools/{PACKAGE}/__init__.py": b""}


def in_words(counts: tuple[int, int], thing: str) -> str:
    """How many of the game and of the campaign editor."""
    game, editor = (f"{count or 'no'} {thing}{'s' * (count != 1)}" for count in counts)
    return f"{game} of the game and {editor if counts[1] else 'none'} of the campaign editor"


def filled(text: str) -> str:
    """A file of project/ with the addresses and checksums of the toolchain, `@SP5_URL@`, `@SP5_SHA256@`, and with what the tables of the
    names in front come to: `@NAMES_IN_FRONT@`, `@NAMES_IN_FRONT_FILES@`."""
    game, editor = (tsv.read(path) if path.is_file() else [] for path in
                    (ROOT / "config/exact" / folder / names_in_front.TABLE for folder in ("", "editor")))
    functions = tuple(sum(len(row["turns"].split(" ")) for row in rows) for rows in (game, editor))
    text = text.replace("@NAMES_IN_FRONT@", in_words(functions, "function")).replace("@NAMES_IN_FRONT_FILES@", in_words((len(game), len(editor)), "file"))
    media = {name: SPEC["toolchain"]["media"][key] for name, key in
             {"SP5": "vc6-sp5", "SP3": "vc6-sp3", "VC5": "vc5-rtm", "DIRECTX": "directx", "MSVCRT": "runtime"}.items()}
    return re.sub(r"@([A-Z0-9]+)_(URL|SHA256)@", lambda place: media[place[1]][place[2].lower()], text)


def files(moved: list[tuple[str, int, str]]) -> dict[str, bytes]:
    return {**cmake(), **workspace(), **retail_tables(), "cmake/exact-lines.tsv": lines(moved), "cmake/pictures.tsv": pictures(), **exact_tables(), **in_front(),
            **tools()}
