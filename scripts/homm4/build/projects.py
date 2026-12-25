"""homm4.build.projects - the game as a workspace of Visual C++ 6.

    homm4 projects            whether the files say what the build does
    homm4 projects --write    write them

    config/units.toml       sources, flags of both builds, include directories --+
    config/retail/link-order.tsv    the order of the sources --------------------+--> src/heroes4.dsw
    link.py, debug_link.py          the libraries of both links -----------------+    src/game/heroes4.dsp
    the #include lines              the headers ---------------------------------+

The files are ours: no byte of the original ones survives. docs/reference/vc6-projects.md says what in them is evidence. Nobody edits
them: write them again when a source, a header or a library has come or gone.
"""
from __future__ import annotations

import argparse
import ntpath
import os
from collections import Counter
from pathlib import Path

from homm4.build import debug_link, link
from homm4.cleanliness import scan
from homm4.core import tables, tsv
from homm4.core.project import ROOT, includes, sources

NAME = "heroes4"
WORKSPACE = ROOT / f"src/{NAME}.dsw"
PROJECT = ROOT / f"src/game/{NAME}.dsp"
RELEASE, DEBUG = f"{NAME} - Win32 Release", f"{NAME} - Win32 Debug"
TYPE = '"Win32 (x86) Application"'
#: The groups that the IDE makes for a new application.
GROUPS = {"Source Files": "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat", "Header Files": "h;hpp;hxx;hm;inl",
          "Resource Files": "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"}
#: The order in which the IDE writes the options.
ORDER = ("/nologo", "/M", "/GR", "/GX", "/O", "/I", "/D", "/Y", "/GZ", "/c")
#: Settings of which a file has one: its own replaces that of the project.
ONE_OF = ("/Ob", "/Y")
COMMENT = ("# Written by `homm4 projects --write` from the tables of the build; no original file survives.",
           "# docs/reference/vc6-projects.md says what is evidence here.")


def there(path: Path) -> str:
    """The path as the project file has it."""
    return ntpath.normpath(ntpath.join(".", os.path.relpath(path, PROJECT.parent).replace("/", "\\")))


def source_line(path: Path) -> str:
    name = there(path)
    return f"SOURCE={name}" if name.startswith("..") else f"SOURCE=.\\{name}"


def option(flag: str) -> str:
    """`/DNDEBUG` is `/D "NDEBUG"` in the IDE, `/Yuprecompiled.h` is `/Yu"precompiled.h"`."""
    if flag.startswith("/D"):
        return f'/D "{flag[2:]}"'
    return f'{flag[:3]}"{flag[3:]}"' if flag.startswith("/Y") else flag


def options(flags: tuple[str, ...]) -> str:
    """The compiler's line for the project. The IDE itself names the precompiled header, by the project."""
    known = [f'/I "{there(folder)}"' for folder in includes()] + [option(flag) for flag in flags if not flag.startswith("/Fp")]
    return " ".join(sorted(known, key=lambda text: next(at for at, start in enumerate(ORDER) if text.startswith(start))))


def own_settings(unit: str, flags: tuple[str, ...], usual: tuple[str, ...]) -> list[str]:
    """What a file has otherwise than the project."""
    more, less = ([flag for flag in one if flag not in other and not flag.startswith("/Fp")] for one, other in ((flags, usual), (usual, flags)))
    lines = [f"# ADD CPP {' '.join(map(option, more))}"] if more else []
    for flag in less:
        if any(flag.startswith(kind) and any(new.startswith(kind) for new in more) for kind in ONE_OF):
            continue
        if not flag.startswith("/Y"):
            raise SystemExit(f"[projects] {unit}: a file of a project cannot do without {flag}")
        lines.append("# SUBTRACT CPP /YX /Yc /Yu")
    return lines


def by_configuration(release: list[str], debug: list[str]) -> list[str]:
    return [f'!IF  "$(CFG)" == "{RELEASE}"', "", *release, "", f'!ELSEIF  "$(CFG)" == "{DEBUG}"', "", *debug, "", "!ENDIF "]


def linker(names: tuple[str, ...], rest: str) -> str:
    return " ".join(f"{name}.lib" for name in names) + f' /nologo /subsystem:windows {rest} /libpath:"{there(link.FOLDER)}"'


def settings(folder: str, define: str, compiler: str, libraries: str) -> list[str]:
    """One configuration. The IDE keeps every setting twice: as the project was made, and as it is."""
    lines = []
    for base in ("BASE ", ""):
        lines += [f"# PROP {base}Use_MFC 0", f"# PROP {base}Use_Debug_Libraries {int(define == '_DEBUG')}",
                  f'# PROP {base}Output_Dir "{folder}"', f'# PROP {base}Intermediate_Dir "{folder}"', f'# PROP {base}Target_Dir ""']
    for tool, line in (("CPP", compiler), ("RSC", f'/l 0x409 /d "{define}"'), ("LINK32", libraries)):
        lines += [f"# ADD BASE {tool} {line}", f"# ADD {tool} {line}"]
    return lines


def files() -> tuple[list[Path], list[Path]]:
    """(the sources in the order of the link, their headers by name)"""
    own = [sources()[row.unit].path for row in tables.link_order() if row.unit in scan.units()]
    headers = {header for path in own for header in scan.closure(path)}
    return own, sorted(headers, key=lambda path: (path.name.lower(), str(path)))


def project() -> str:
    unit_of = {row.path: unit for unit, row in sources().items()}
    own, headers = files()
    flags = {path: sources()[unit_of[path]].flags for path in own}
    usual = Counter(flags.values()).most_common(1)[0][0]
    debug, = {sources()[unit_of[path]].debug_flags for path in own}         # one set for all of them
    release_build = settings("Release", "NDEBUG", options(usual), linker(link.LIBRARIES, "/machine:I386 /opt:ref"))
    debug_build = settings("Debug", "_DEBUG", options(debug), linker(
        debug_link.LIBRARIES, f'/incremental:no /map /debug /machine:I386 /mapinfo:fixups /out:"Debug/{NAME}_debug.exe"'))
    lines = [f'# Microsoft Developer Studio Project File - Name="{NAME}" - Package Owner=<4>',
             "# Microsoft Developer Studio Generated Build File, Format Version 6.00", "# ** DO NOT EDIT **", "", *COMMENT, "",
             f"# TARGTYPE {TYPE} 0x0101", "", f"CFG={DEBUG}",
             "!MESSAGE This is not a valid makefile. To build this project using NMAKE,", "!MESSAGE use the Export Makefile command and run",
             "!MESSAGE ", f'!MESSAGE NMAKE /f "{NAME}.mak".', "!MESSAGE ", "!MESSAGE You can specify a configuration when running NMAKE",
             "!MESSAGE by defining the macro CFG on the command line. For example:", "!MESSAGE ",
             f'!MESSAGE NMAKE /f "{NAME}.mak" CFG="{DEBUG}"', "!MESSAGE ", "!MESSAGE Possible choices for configuration are:", "!MESSAGE ",
             f'!MESSAGE "{RELEASE}" (based on {TYPE})', f'!MESSAGE "{DEBUG}" (based on {TYPE})', "!MESSAGE ", "",
             "# Begin Project", "# PROP AllowPerConfigDependencies 0", '# PROP Scc_ProjName ""', '# PROP Scc_LocalPath ""', "CPP=cl.exe", "RSC=rc.exe",
             "LINK32=link.exe", "", *by_configuration(release_build, debug_build),
             "", "# Begin Target", "", f'# Name "{RELEASE}"', f'# Name "{DEBUG}"']
    listed = {"Source Files": [*own, link.SCRIPT], "Header Files": headers, "Resource Files": []}
    for group, filter_ in GROUPS.items():
        lines += [f'# Begin Group "{group}"', "", f'# PROP Default_Filter "{filter_}"']
        for path in listed[group]:
            special = own_settings(unit_of[path], flags[path], usual) if path in flags else []
            lines += ["# Begin Source File", "", source_line(path), *(["", *by_configuration(special, []), ""] if special else []),
                      "# End Source File"]
        lines.append("# End Group")
    return "\r\n".join([*lines, "# End Target", "# End Project", ""])


def workspace() -> str:
    line, empty = "#" * 79, ["{{{", "}}}", ""]
    where = os.path.relpath(PROJECT, WORKSPACE.parent).replace("/", "\\")
    return "\r\n".join(["Microsoft Developer Studio Workspace File, Format Version 6.00",
                        "# WARNING: DO NOT EDIT OR DELETE THIS WORKSPACE FILE!", *COMMENT, "", line, "",
                        f'Project: "{NAME}"=.\\{where} - Package Owner=<4>', "", "Package=<5>", *empty, "Package=<4>", *empty, line, "",
                        "Global:", "", "Package=<5>", *empty, "Package=<3>", *empty, line, "", ""])


def write() -> list[Path]:
    """The files that changed."""
    return [path for path, text in ((WORKSPACE, workspace()), (PROJECT, project())) if tsv.write_if_changed(path, text.encode("latin-1"))]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 projects", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args(argv)
    if args.write:
        print("[projects] written: " + (", ".join(str(path.relative_to(ROOT)) for path in write()) or "nothing, both are up to date"))
        return 0
    old = [path for path, text in ((WORKSPACE, workspace()), (PROJECT, project()))
           if not path.is_file() or path.read_bytes() != text.encode("latin-1")]
    own, headers = files()
    print(f"[projects] {len(own)} sources, {len(headers)} headers; " +
          (f"out of date, run `homm4 projects --write`: {', '.join(str(path.relative_to(ROOT)) for path in old)}" if old else "up to date"))
    return bool(old)


if __name__ == "__main__":
    raise SystemExit(main())
