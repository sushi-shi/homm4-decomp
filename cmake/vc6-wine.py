#!/usr/bin/env python3
"""Run a tool of Visual C++ 6.0 under Wine for CMake on Linux.

    vc6-wine.py cl|link|lib|rc [arguments...]

cmake/vc6-wine.cmake writes one script for each tool into the build directory, which calls this file with

    VC6WINE_MSVC_DIR      the folder of Visual C++ with bin/, include/ and lib/, and mfc/ for the campaign editor
    VC6WINE_DIRECTX_DIR   the folder of the DirectX SDK with include/ and lib/, which comes first

The tools cannot read Linux paths, so an argument that is one, or an option followed by one (`/Fo/home/...`, `-I/nix/...`), also
inside a response file, gets the name that Wine has for it: Z:\\home\\...

Under load Wine sometimes loses a run without a word: success without the file, or failure without text. Only such a run is repeated.
"""
from __future__ import annotations

import os
import re
import subprocess
import sys
import tempfile
from functools import cache
from pathlib import Path

TOOLS = {"cl": "cl.exe", "link": "link.exe", "lib": "lib.exe", "rc": "rc.exe"}
OPTION_WITH_PATH = re.compile(r"([-/][A-Za-z]+:?)(/.+)")
#: What Wine prints around a program's own output.
NOISE = re.compile(r"libEGL warning:|pci id for fd|MESA-LOADER:|wine:|(?:[0-9a-f]{4}:)?(?:err|fixme|warn):|\s*$")
INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.M)
#: Windows takes 32,767 characters. What is longer goes into a response file.
LONGEST = 16000


def find(folder: Path, name: str) -> Path:
    """The file of this name in any case."""
    return next(path for path in folder.iterdir() if path.name.lower() == name.lower())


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
    expected, given = outputs(arguments), arguments
    environment = {"WINEDEBUG": "-all", "WINEDLLOVERRIDES": "mscoree,mshtml=", **os.environ,
                   "INCLUDE": f"{windows(directx)}\\include;{windows(msvc)}\\include",
                   "LIB": f"{windows(directx)}\\lib;{windows(msvc)}\\lib;{windows(msvc)}\\mfc\\LIB"}
    with tempfile.TemporaryDirectory(prefix="vc6wine-") as scratch:
        arguments = [response_file(argument, Path(scratch)) if argument.startswith("@") else translate(argument) for argument in arguments]
        if sum(map(len, arguments)) > LONGEST:
            arguments = [listed(arguments, Path(scratch) / "arguments.rsp")]
        for _attempt in range(3):
            for path in expected if tool == "cl" else ():
                path.unlink(missing_ok=True)
            code, text = run(["wine", str(find(msvc / "bin", TOOLS[tool])), *arguments], environment, Path.cwd())
            said = "".join(line for line in text.splitlines(True) if not NOISE.match(line))
            written = all(path.is_file() for path in expected)
            if (code == 0 and written) or (code != 0 and said):
                break
        sys.stdout.write(said)
        if code == 0 and not written:
            print(f"vc6-wine: {TOOLS[tool]} wrote no {', '.join(map(str, expected))}", file=sys.stderr)
            return 1
    if code == 0 and tool == "cl" and expected:
        write_depfile(expected[0], Path(given[-1]), [Path(argument[2:]) for argument in given if argument.startswith(("-I", "/I"))])
    return code


if __name__ == "__main__":
    sys.exit(main())
