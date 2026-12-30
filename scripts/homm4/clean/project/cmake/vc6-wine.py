#!/usr/bin/env python3
"""Run a tool of Visual C++ 6.0 under Wine for CMake on Linux.

    vc6-wine.py cl|link|lib|rc [arguments...]

cmake/vc6-wine.cmake writes one script for each tool into the build directory, which calls this file with

    VC6WINE_MSVC_DIR      the folder of Visual C++ with bin/, include/ and lib/
    VC6WINE_DIRECTX_DIR   the folder of the DirectX SDK with include/ and lib/, which comes first
    VC6WINE_FAKETIME, VC6WINE_RUNTIME, WINEPREFIX     only for the exact build
    VC6WINE_HOME, VC6WINE_SIGNATURE                   only there, for a library: where its compiler stands on drive C:, and the number of
                                                      the compiler (product/build) that signed the original's objects
    VC6WINE_PROGRAM                                   only there: campaign_editor.exe for what belongs to that program (PROGRAMS)
    VC6WINE_HEADERS                                   only there, with that program: the folder of tools/editor_headers.py

The usual build. The tools cannot read Linux paths, so an argument that is one, or an option followed by one (`/Fo/home/...`, `-I/nix/...`),
also inside a response file, gets the name that Wine has for it: Z:\\home\\...

The exact build. The result depends on more than the sources (docs/exact-build.md):

    folder names    the compiler sees C:\\Work\\game\\x.cpp and C:\\Work\\game\\x.h, links in a Wine prefix of the build. The campaign editor
                    had a folder of its own with copies of the game's files, C:\\Work\\campaign_editor; its tables lie in
                    cmake/campaign_editor, and the ones named here are the game's
    lines           most files are read from a copy with some lines more: cmake/exact-lines.tsv
    names in front  the compiler of the sources in cmake/names-in-front.tsv is a copy that counts so many names more in front of them
    clock           it stands still, for each source at the second of cmake/build-times.tsv
    lost functions  three objects get functions without code, which the linker drops again: cmake/gamespy.tsv
    C runtime       the linker runs on Microsoft's MSVCRT.DLL, all other tools on Wine's
    the link        a copy of the linker reads copies of some objects, in which the tables of cmake/exact-link are written

Under load Wine sometimes loses a run without a word: success without the file, or failure without text. Only such a run is repeated.
"""
from __future__ import annotations

import fcntl
import os
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from datetime import datetime, timezone
from functools import cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = {"cl": "cl.exe", "link": "link.exe", "lib": "lib.exe", "rc": "rc.exe"}
OPTION_WITH_PATH = re.compile(r"([-/][A-Za-z]+:?)(/.+)")
#: What Wine prints around a program's own output.
NOISE = re.compile(r"libEGL warning:|pci id for fd|MESA-LOADER:|wine:|(?:[0-9a-f]{4}:)?(?:err|fixme|warn):|\s*$")
INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.M)
#: Windows takes 32,767 characters. What is longer goes into a response file.
LONGEST = 16000
#: The clock of a source without a time of its own: midnight of 24 December 2002, UTC.
CLOCK = 1040688000
#: The folder of the tables for the link, and that beside the program for the copies that this link reads.
TOLD = "exact-link"
#: How the build tells the linker of a folder with libraries. The linker looks there before it looks into LIB.
LIBPATH = "/libpath:"
#: Folder of the source tree -> its place on drive C:, for both programs.
PLACES = {"include": "Work/include", "vendor": "Work/vendor"}


@dataclass(frozen=True)
class Program:
    """What the exact builds of the two programs have otherwise."""
    home: str                       # the folder on drive C: in which its makers compiled it
    folders: tuple[str, ...]        # those of the source tree that were this one: the headers stood beside the sources. Of two files
    #                                 with one name the later one stands there
    tables: str
    mfc: bool = False               # whether its compiler and its linker look into the folders of MFC, too


GAME_EXE = "heroes4.exe"
PROGRAMS = {
    GAME_EXE: Program("Work/game", ("src/game", "include/game"), "cmake"),
    "campaign_editor.exe": Program("Work/campaign_editor", ("src/game", "include/game", "src/campaign_editor", "include/campaign_editor"),
                                   "cmake/campaign_editor", mfc=True)}


def find(folder: Path, name: str) -> Path | None:
    """The file of this name in any case."""
    return next((path for path in folder.iterdir() if path.name.lower() == name.lower()), None)


# Paths

@cache
def top_folders() -> frozenset[str]:
    return frozenset(entry.name for entry in os.scandir("/") if entry.is_dir())


def is_path(text: str) -> bool:
    parts = text.split("/")
    return len(parts) > 2 and not parts[0] and parts[1] in top_folders()


def windows(path: str | Path) -> str:
    return "Z:" + str(path).replace("/", "\\")


def translate(argument: str) -> str:
    """An argument, with the Linux path in it as Wine calls it."""
    text = argument.strip('"')
    if is_path(text):
        text = windows(text)
    elif (match := OPTION_WITH_PATH.fullmatch(text)) and is_path(match[2]):
        text = match[1] + windows(match[2])
    else:
        return argument
    return f'"{text}"' if '"' in argument else text


def words(argument: str) -> list[str]:
    """The arguments that `@file` stands for."""
    return re.findall(r'(?:[^\s"]+|"[^"]*")+', Path(argument[1:]).read_text("latin-1"))


def response_file(argument: str, scratch: Path) -> str:
    """`@file` -> a copy of the file with translated paths."""
    return listed(list(map(translate, words(argument))), scratch / Path(argument[1:]).name)


def listed(arguments: list[str], file: Path) -> str:
    file.write_text("\n".join(arguments) + "\n", "latin-1")
    return "@" + windows(file)


def outputs(arguments: list[str]) -> list[Path]:
    """The files that the tool has to write."""
    found = [Path(argument[len(option):]) for argument in arguments for option in ("/out:", "/fo") if argument.lower().startswith(option)]
    # CMake gives RC the name behind a space.
    return [Path(arguments[arguments.index("/fo") + 1]) if path == Path() else path for path in found]


# Headers, for Ninja: Visual C++ 6 does not list them

@cache
def entries(folder: Path) -> dict[str, Path]:
    return {path.name.lower(): path for path in folder.iterdir()} if folder.is_dir() else {}


def headers(source: Path, folders: list[Path]) -> list[Path]:
    """Every header of the tree that the source can reach, whatever `#if` says."""
    found, waiting = set(), [source]
    while waiting:
        file = waiting.pop()
        for name in INCLUDE.findall(file.read_bytes()):
            *way, leaf = os.fsdecode(name).replace("\\", "/").split("/")
            header = next((header for folder in (file.parent, *folders) if (header := entries(folder.joinpath(*way)).get(leaf.lower()))), None)
            if header and header not in found:
                found.add(header)
                waiting.append(header)
    return sorted(found)


def write_depfile(object_: Path, source: Path, folders: list[Path]) -> None:
    names = [str(path).replace("$", "$$").replace(" ", "\\ ").replace("#", "\\#") for path in (object_, *headers(source, folders))]
    Path(f"{object_}.d").write_text(names[0] + ": " + " ".join(names[1:]) + "\n")


# The exact build

def link_to(place: Path, target: Path) -> None:
    if place.is_symlink() and os.readlink(place) == str(target):
        return
    place.parent.mkdir(parents=True, exist_ok=True)
    fresh = place.with_name(f"{place.name}.new")
    fresh.unlink(missing_ok=True)
    fresh.symlink_to(target)
    fresh.replace(place)


def copies(program: Program, folder: Path) -> dict[str, Path]:
    """File of the source tree -> its copy with what exact-lines.tsv puts into it."""
    table, found = ROOT / program.tables / "exact-lines.tsv", {}
    for row in table.read_text().splitlines():
        if not row.startswith(("#", "file\t")):
            name, line, insert = row.split("\t")
            found.setdefault(name, []).append((int(line), insert))
    made = {}
    for name, places in found.items():
        source, made[name] = ROOT / name, folder / name
        if not source.is_file():
            continue
        newest = max(source.stat().st_mtime_ns, table.stat().st_mtime_ns)
        if made[name].is_file() and made[name].stat().st_mtime_ns >= newest:
            continue
        lines = source.read_bytes().split(b"\n")
        for line, insert in reversed(places):
            lines[line - 1:line - 1] = [b""] * int(insert) if insert.isdigit() else [b'#include "%s"' % insert.encode()]
        made[name].parent.mkdir(parents=True, exist_ok=True)
        fresh = made[name].with_name(f"{made[name].name}.new")
        fresh.write_bytes(b"\n".join(lines))
        fresh.replace(made[name])
    return made


def home() -> str:
    """The folder of this Visual C++ on drive C:, the usual one or that of an older compiler for a library."""
    return os.environ.get("VC6WINE_HOME", "Program Files/Microsoft Visual Studio")


def bought() -> dict[str, str]:
    """Folder on drive C: -> that of VC6WINE_HEADERS which stands there, in the order in which the compiler looks into them."""
    if "VC6WINE_HEADERS" not in os.environ:
        return {}
    sys.path.insert(0, str(ROOT / "tools"))
    from heroes4.project import SPEC
    return SPEC["inputs"]["editor"]["headers"]["drive"]


def prepare(program: Program, prefix: Path, msvc: Path, directx: Path, environment: dict[str, str]) -> None:
    """Have a prefix with the names on drive C: and a running server. One tool at a time looks at it."""
    prefix.mkdir(parents=True, exist_ok=True)
    with (prefix.parent / "prefix.lock").open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        quiet = {"env": environment, "stdin": subprocess.DEVNULL, "stdout": subprocess.DEVNULL, "stderr": subprocess.DEVNULL}
        if not (prefix / "system.reg").is_file():
            subprocess.run(["wineboot", "-i"], check=True, **quiet)
            subprocess.run(["wineserver", "-w"], check=True, **quiet)
            runtime = prefix / "drive_c/windows/syswow64/msvcrt.dll"
            runtime.unlink()
            shutil.copyfile(os.environ["VC6WINE_RUNTIME"], runtime)
        drive, made = prefix / "drive_c", copies(program, prefix.parent / "copies" / Path(program.home).name)
        for folder, place in PLACES.items():
            link_to(drive / place, ROOT / folder)
        for name, folder in {name: folder for folder in program.folders for name in os.listdir(ROOT / folder)}.items():
            link_to(drive / program.home / name, made.get(f"{folder}/{name}", ROOT / folder / name))
        link_to(drive / program.home / "va.h", ROOT / "cmake/va.h")
        link_to(drive / "mssdk/include", directx / "include")
        link_to(drive / home() / "VC98/Include", msvc / "include")
        if program.mfc and (msvc / "mfc/INCLUDE").is_dir():
            link_to(drive / home() / "VC98/MFC/Include", msvc / "mfc/INCLUDE")
        for place, folder in bought().items():
            link_to(drive / place, Path(os.environ["VC6WINE_HEADERS"]).resolve() / folder)
        # A new server starts its services with the first program, which must not have a clock that stands still.
        if subprocess.run(["wineserver", "-p120"], check=False, **quiet).returncode != 2:
            subprocess.run(["wine", "cmd", "/c", "exit"], check=True, **quiet)


def on_drive_c(program: Program, path: Path) -> str | None:
    """The name on drive C: of a file or folder of the tree. A file that CMake tries the compiler with has none."""
    places = dict.fromkeys(program.folders, program.home) | PLACES
    folder = next((folder for folder in places if path.resolve().is_relative_to(ROOT / folder)), None)
    return folder and "\\".join(["C:", *places[folder].split("/"), *path.resolve().relative_to(ROOT / folder).parts])


def second(program: Program, name: str) -> int:
    rows = [line.split("\t") for line in (ROOT / program.tables / "build-times.tsv").read_text().splitlines() if not line.startswith("#")]
    return next((int(row[1]) for row in rows if row[0] == name), CLOCK)


def stop_clock(program: Program, environment: dict[str, str], name: str) -> None:
    now = datetime.fromtimestamp(second(program, name), timezone.utc)
    environment |= {"LD_PRELOAD": os.environ["VC6WINE_FAKETIME"], "FAKETIME": now.strftime("%Y-%m-%d %H:%M:%S"),
                    "FAKETIME_DONT_FAKE_MONOTONIC": "1", "NO_FAKE_STAT": "1"}


def compiled_again(arguments: list[str]) -> Path:
    """The source of a compile. One that heroes4_again() wrote only names the file that it stands for."""
    source = Path(arguments[-1])
    if source.parent.name == "again" and (name := INCLUDE.match(source.read_bytes())):
        folders = [Path(argument[2:]) for argument in arguments if argument.startswith(("-I", "/I"))]
        return next(folder / os.fsdecode(name[1]) for folder in folders if (folder / os.fsdecode(name[1])).is_file())
    return source


def exact_compile(program: Program, arguments: list[str], environment: dict[str, str]) -> tuple[list[str], Path]:
    """The command as the original build could have had it, and the folder to run it in: that of the object."""
    source, flags, folders, object_ = compiled_again(arguments), [], [], None
    for argument in arguments[:-1]:
        if argument.startswith(("-I", "/I")):
            folders.append(Path(argument[2:]))
        elif argument.startswith("/Fo"):
            object_ = Path(argument[3:]).resolve()
        elif argument.startswith("/Fp"):
            flags.append(f"/Fp{Path(argument[3:]).name}")
        elif not argument.startswith(("/Fd", "/FS", "-c", "/nologo")):
            flags.append(argument)
    # The program's own headers are not in INCLUDE: they stand beside the sources, where `#include "x.h"` looks first. An older compiler
    # of a library has no MFC.
    names, tree = [on_drive_c(program, folder) for folder in folders], "\\".join(["C:", *home().split("/"), "VC98"])
    environment["INCLUDE"] = ";".join([*(name for name in names if name != "\\".join(["C:", *program.home.split("/")])), r"C:\mssdk\include",
                                       tree + r"\Include", *([tree + r"\MFC\Include", *("C:\\" + place.replace("/", "\\") for place in bought())]
                                                             if program.mfc and "VC6WINE_HOME" not in os.environ else [])])
    stop_clock(program, environment, source.name)
    return ["/nologo", "/c", *flags, f"/Fo{object_.name}", on_drive_c(program, source)], object_.parent


def counting(program: Program, unit: str, stock: Path) -> Path:
    """The compiler of a source: the copy that counts more names in front of it, if the table asks for one (tools/heroes4/names_in_front.py)."""
    sys.path.insert(0, str(ROOT / "tools"))
    from heroes4 import names_in_front
    more = names_in_front.read(ROOT / program.tables / names_in_front.TABLE).get(unit, 0)
    return names_in_front.compiler(stock.parent, Path(os.environ["WINEPREFIX"]).parent / "told", more) if more else stock


def exact_link(program: Program, arguments: list[str], environment: dict[str, str], msvc: Path, folder: Path) -> tuple[list[str], Path]:
    """The link of a program with what its tables in exact-link say, and the linker to run.

        x.cpp.obj --+-- no table names it ------------------------------> x.cpp.obj
                    +-- order, bss, mark, fold, checksum --> exact-link/x.cpp.obj     the same code and data, other numbers in its tables
        LIBCMT.LIB, LIBCPMT.LIB ----- fold ----------> exact-link/*.LIB         found first, by LIB
        haw32m.lib ------------------ fold ----------> exact-link/haw32m.lib
        LINK.EXE -------------------------------------> exact-link/link.exe      moves the functions of fold.tsv to the front

    The objects of the build and the compiler's files stay as they are (tools/heroes4/exact_link.py)."""
    sys.path.insert(0, str(ROOT / "tools"))
    from heroes4 import exact_link as told
    decisions, doubts = told.read(ROOT / program.tables / TOLD), told.Doubts()
    folder.mkdir(parents=True, exist_ok=True)
    given, own = set(), [Path(argument[len(LIBPATH):]) for argument in arguments if argument.lower().startswith(LIBPATH)]
    for at, argument in enumerate(arguments):
        path = Path(argument.strip('"'))
        if path.suffix.lower() == ".obj":
            data = told.changed(path.name.partition(".")[0], path.read_bytes(), decisions, doubts)
            if data is not None:
                (folder / path.name).write_bytes(data)
                arguments[at] = str(folder / path.name)
        elif path.stem in told.VENDORS and path.suffix.lower() == ".lib":
            (folder / path.name).write_bytes(told.library(path.stem, path, decisions, doubts))
            arguments[at] = str(folder / path.name)
            given.add(path.stem)
    # The libraries that an object asks for: the compiler's own two, and all others that a table names. LINK has to find the copies first.
    named = {unit.partition("/")[0] for unit in decisions.ranks if "/" in unit}
    for name in sorted({*told.RUNTIME, *named} - given):
        library = next(found for shelf in (*own, msvc / "lib", msvc / "mfc/LIB") if (found := find(shelf, f"{name}.lib")))
        (folder / library.name).write_bytes(told.library(name, library, decisions, doubts))
    if own:
        arguments.insert(0, f"{LIBPATH}{folder}")
    for name in told.PARTS:
        shutil.copyfile(find(msvc / "bin", name), folder / name)
    (folder / TOOLS["link"]).write_bytes(told.linker(find(msvc / "bin", TOOLS["link"]).read_bytes()))
    environment["LIB"] = f"{windows(folder)};{environment['LIB']}"
    for line in doubts.lines[:told.SHOWN]:      # a table that does not fit the objects: the program will differ, and the comparison says where
        print(f"vc6-wine: {program.tables}/{TOLD}: {line}", file=sys.stderr)
    if len(doubts.lines) > told.SHOWN:
        print(f"vc6-wine: {program.tables}/{TOLD}: and {len(doubts.lines) - told.SHOWN} rows more that do not fit", file=sys.stderr)
    return arguments, folder / TOOLS["link"]


# Running

def run(command: list[str], environment: dict[str, str], folder: Path) -> tuple[int, str]:
    with tempfile.TemporaryFile() as log:       # not a pipe: the Wine server inherits it and keeps it open
        code = subprocess.run(command, env=environment, cwd=folder, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                              check=False).returncode
        log.seek(0)
        return code, log.read().decode("latin-1")


def main() -> int:
    tool, arguments = sys.argv[1], sys.argv[2:]
    msvc, directx = Path(os.environ["VC6WINE_MSVC_DIR"]), Path(os.environ["VC6WINE_DIRECTX_DIR"])
    folder, expected, given, command = Path.cwd(), outputs(arguments), arguments, find(msvc / "bin", TOOLS[tool])
    linked = PROGRAMS.get(expected[0].name) if tool == "link" and expected else None        # and not a DLL that CMake or the build makes
    program = linked or PROGRAMS[os.environ.get("VC6WINE_PROGRAM", GAME_EXE)]
    environment = {"WINEDEBUG": "-all", "WINEDLLOVERRIDES": "mscoree,mshtml=", **os.environ,
                   "INCLUDE": f"{windows(directx)}\\include;{windows(msvc)}\\include",
                   "LIB": f"{windows(msvc)}\\lib;{windows(msvc)}\\mfc\\LIB" if program.mfc else f"{windows(directx)}\\lib;{windows(msvc)}\\lib"}
    if exact := "VC6WINE_FAKETIME" in os.environ:
        environment["TZ"] = "UTC"       # already when the prefix is made: the linker asks Windows for the local time and the zone
        prepare(program, Path(os.environ["WINEPREFIX"]), msvc, directx, environment)
    with tempfile.TemporaryDirectory(prefix="vc6wine-") as scratch:
        if exact and tool == "cl" and on_drive_c(program, compiled_again(arguments)):
            command = counting(program, Path(given[-1]).stem, command)
            arguments, folder = exact_compile(program, arguments, environment)
        elif exact and linked:
            arguments = [word for argument in arguments for word in (words(argument) if argument.startswith("@") else [argument])]
            arguments, command = exact_link(program, arguments, environment, msvc, expected[0].resolve().parent / TOLD)
            arguments = list(map(translate, arguments))
        else:
            arguments = [response_file(argument, Path(scratch)) if argument.startswith("@") else translate(argument) for argument in arguments]
        if sum(map(len, arguments)) > LONGEST:
            arguments = [listed(arguments, Path(scratch) / "arguments.rsp")]
        if exact and tool == "link":
            stop_clock(program, environment, expected[0].name)
            environment["WINEDLLOVERRIDES"] += ";msvcrt=n,b"
        for _attempt in range(3):
            for path in expected if tool == "cl" else ():
                path.unlink(missing_ok=True)
            code, text = run(["wine", str(command), *arguments], environment, folder)
            said = "".join(line for line in text.splitlines(True) if not NOISE.match(line))
            written = all(path.is_file() for path in expected)
            if (code == 0 and written) or (code != 0 and said):
                break
        sys.stdout.write(said)
        if code == 0 and not written:
            print(f"vc6-wine: {TOOLS[tool]} wrote no {', '.join(map(str, expected))}", file=sys.stderr)
            return 1
    if code == 0 and tool == "cl" and expected and exact and Path(given[-1]).parent == ROOT / "src/game" and given[-1].endswith(".c"):
        sys.path.insert(0, str(ROOT / "tools"))
        from heroes4 import placeholders
        placeholders.add(expected[0], ROOT / "cmake/gamespy.tsv")
    if code == 0 and tool == "cl" and expected and "VC6WINE_SIGNATURE" in os.environ:
        sys.path.insert(0, str(ROOT / "tools"))
        from heroes4 import coff
        object_ = coff.Coff.read(expected[0])
        coff.sign(object_, tuple(map(int, os.environ["VC6WINE_SIGNATURE"].split("/"))))
        expected[0].write_bytes(object_.write())
    if code == 0 and tool == "cl" and expected:
        write_depfile(expected[0], Path(given[-1]), [Path(argument[2:]) for argument in given if argument.startswith(("-I", "/I"))])
    return code


if __name__ == "__main__":
    sys.exit(main())
