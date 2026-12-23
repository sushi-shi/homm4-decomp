#!/usr/bin/env python3
"""Assemble the original tools from pinned media (run by create-toolchain-release.nix).

    create-toolchain-release.py REQUEST.json OUT

msvc6-sp3  homm3-decomp's published Visual C++ 6.0 SP3 tree, unchanged. Its own
           builder made it from the Visual Studio 6.0 disc, TechNet's SP3 and
           the DirectX 7 SDK, and restored the long header names.
msvc6-sp5  the same tree with every VC98 file of Service Pack 5 laid over it, as
           setup does. Two things about vs6sp5.exe (homm2-decomp found them):
           - its cabinets are one chain. cabextract follows it from the first
             volume; 7z leaves out members that span volumes.
           - there is no c2.dll. Four back ends stand outside the cabinets, one
             for each edition; the Enterprise one is msvcep.dll.
runtime    SP5's MSVCRT.DLL: LINK sorts imports with this runtime's qsort.

Every file of [toolchain.compilers.<name>.files] must have its pinned SHA-256.
A pin left empty stops the build and prints the hash to enter.
"""
from __future__ import annotations

import hashlib
import json
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path


def child(directory: Path, name: str) -> Path | None:
    """The entry of `directory` with this name in any case."""
    return next((path for path in sorted(directory.iterdir())
                 if path.name.lower() == name.lower()), None)


def find(root: Path, relative: str) -> Path:
    path = root
    for part in relative.split("/"):
        path = child(path, part)
        if path is None:
            raise SystemExit(f"{relative} is not in {root}")
    return path


def overlay(source: Path, target: Path) -> list[str]:
    """Copy a tree over another, whatever the case of its names; what it replaced."""
    replaced = []
    for path in sorted(source.rglob("*")):
        if not path.is_file():
            continue
        relative, place = path.relative_to(source), target
        for part in relative.parts:
            place = child(place, part) or place / part
            if part != relative.parts[-1]:
                place.mkdir(exist_ok=True)
        if place.exists():
            replaced.append(str(place.relative_to(target)))
        shutil.copyfile(path, place)
    return replaced


def unpack(program: list[str]) -> None:
    subprocess.run(program, check=True, stdout=subprocess.DEVNULL)


def stamps(library: Path) -> set[tuple[int, int]]:
    """(tool, build) of every object of a COFF archive: the @comp.id symbols."""
    data, at, found = library.read_bytes(), 8, set()
    while at + 60 <= len(data):
        size = int(data[at + 48:at + 58])
        member = data[at + 60:at + 60 + size]
        at += 60 + size + (size & 1)
        if member[:2] != b"\x4c\x01":
            continue
        table, count = struct.unpack_from("<II", member, 8)
        for index in range(count):
            if member[table + 18 * index:][:8] == b"@comp.id":
                value, = struct.unpack_from("<I", member, table + 18 * index + 8)
                found.add((value >> 16, value & 0xFFFF))
    return found


def verify(tree: Path, name: str, spec: dict) -> None:
    wrong = []
    for relative, pinned in spec["files"].items():
        actual = hashlib.sha256(find(tree, relative).read_bytes()).hexdigest()
        if actual != pinned:
            wrong.append(f'"{relative}" = "{actual}"' + (f"  # not {pinned}" if pinned else ""))
    for relative, build in spec.get("library_builds", {}).items():
        found = {stamp for tool, stamp in stamps(find(tree, relative)) if tool in (10, 11)}
        if found != {build}:
            wrong.append(f"{relative}: compiled by {sorted(found)}, not {build}")
    if wrong:
        raise SystemExit(f"[toolchain.compilers.{name}] does not hold:\n  " + "\n  ".join(wrong))
    print(f"{name}: {len(spec['files'])} files verified")


def main() -> None:
    request, out = json.loads(Path(sys.argv[1]).read_text()), Path(sys.argv[2])
    pins, media = request["pins"], request["media"]
    out.mkdir()
    with tempfile.TemporaryDirectory() as scratch:
        work = Path(scratch)
        with tarfile.open(media["vc6-sp3"]) as archive:
            archive.extractall(work / "sp3", filter="data")
        sp3 = next((work / "sp3").glob("*/msvc"))
        shutil.copytree(sp3, out / "msvc6-sp3", copy_function=shutil.copyfile)
        shutil.rmtree(out / "msvc6-sp3/lib-rtm")

        cabinets, sp5 = work / "cabinets", work / "sp5"
        unpack(["7z", "x", "-y", f"-o{cabinets}", media["vc6-sp5"], "VS6sp5*.cab"])
        unpack(["cabextract", "-q", "-d", str(sp5), str(find(cabinets, "VS6sp51.cab"))])
        unpack(["7z", "x", "-y", f"-o{sp5}", media["vc6-sp5"], "-x!VS6sp5*.cab"])

        tree = out / "msvc6-sp5"
        shutil.copytree(out / "msvc6-sp3", tree)
        for name in overlay(find(sp5, "vc98"), tree):
            print(f"msvc6-sp5: SP5 replaces {name}")
        shutil.copyfile(find(sp5, "msvcep.dll"), find(tree, "bin/c2.dll"))
        (out / "runtime").mkdir()
        shutil.copyfile(find(sp5, "os/system/msvcrt.dll"), out / "runtime/MSVCRT.DLL")

    for name, spec in pins["compilers"].items():
        verify(out / name, name, spec)
    verify(out, "linker_runtime", pins["linker_runtime"])


if __name__ == "__main__":
    main()
