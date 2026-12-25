#!/usr/bin/env python3
"""The original tools (run by create-toolchain-release.nix).

    create-toolchain-release.py unpack REQUEST.json OUT     the archives of the releases -> one tree for each compiler
    create-toolchain-release.py release REQUEST.json OUT    the original media -> the archives of our release

msvc6-sp3  homm3-decomp's published Visual C++ 6.0 SP3 tree, unchanged. Its own
           builder made it from the Visual Studio 6.0 disc, TechNet's SP3 and
           the DirectX 7 SDK, and restored the long header names.
msvc6-sp5  the same tree with every VC98 file of Service Pack 5 laid over it, as
           setup does. Two things about vs6sp5.exe (homm2-decomp found them):
           - its cabinets are one chain. cabextract follows it from the first
             volume; 7z leaves out members that span volumes.
           - there is no c2.dll. Four back ends stand outside the cabinets, one
             for each edition; the Enterprise one is msvcep.dll.
directx-8.0  the headers and libraries of the DirectX 8.0 SDK, unchanged. The compiler looks there first, so the older DirectX
           files of the same names leave the trees of the compilers: homm3-decomp needed version 7, this game never saw it.
runtime    SP5's MSVCRT.DLL: LINK sorts imports with this runtime's qsort.

Every file of a table `files` in config/project.toml must have its pinned SHA-256.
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
        raise SystemExit(f"[toolchain] {name} does not hold:\n  " + "\n  ".join(wrong))
    print(f"{name}: {len(spec['files'])} files verified")


SP5_TEXT = """\
HoMM4 matching toolchain: Visual C++ 6.0 SP5
C1 12.00.8867; C1XX 12.00.8964; C2 12.00.8966; LINK 6.00.8447; CVTRES 5.00.1736.1
The tree of homm3-toolchain-vc6-sp3 with every VC98 file of Service Pack 5 over it.
C2.DLL is the Enterprise back end, MSVCEP.DLL of the service pack.
DirectX 7 SDK (September 1999) overlays VC6's DirectX 5 files.
target Rich fingerprint: C++ 8966 + SP5 8047 library objects; zlib is C 8447 (SP3).
"""
DIRECTX_TEXT = """\
HoMM4 matching toolchain: DirectX 8.0 SDK, November 2000
The include and lib folders of the SDK, unchanged. Those of 8.0a are the same.
target Rich fingerprint: DXGUID 29/8830; import libraries 37/8755.
"""
RTM_TEXT = """\
HoMM4 second target: Visual C++ 6.0 without a service pack
C1, C1XX and C2 12.00.8168, for the tree of homm3-toolchain-vc6-sp3.
target Rich fingerprint: C++ 8168, Traditional Chinese Complete 3.0.
"""


def unpack_tree(archive: str, target: Path, folder: str = "msvc") -> None:
    """A folder of a release archive as `target`."""
    with tempfile.TemporaryDirectory() as scratch, tarfile.open(archive) as packed:
        packed.extractall(scratch, filter="data")
        shutil.copytree(next(Path(scratch).glob(f"*/{folder}")), target, copy_function=shutil.copyfile)


def base_tree(archive: str, target: Path) -> None:
    unpack_tree(archive, target)
    shutil.rmtree(target / "lib-rtm")       # homm3-decomp's own use


def supersede(directx: Path, tree: Path) -> None:
    """Take the older DirectX files out of a compiler's tree. Its basetsd.h stays: winnt.h of Visual C++ needs one."""
    for folder in ("include", "lib"):
        newer = {path.name.lower() for path in (directx / folder).iterdir()} - {"basetsd.h"}
        for path in sorted((tree / folder).iterdir()):
            if path.is_file() and path.name.lower() in newer:
                path.unlink()


def trees(pins: dict, media: dict, out: Path) -> None:
    out.mkdir()
    base_tree(media["vc6-sp3"], out / "msvc6-sp3")
    unpack_tree(media["vc6-sp5"], out / "msvc6-sp5")
    directx = out / pins["directx"]["folder"]
    unpack_tree(media["directx"], directx, "directx")
    for name in pins["compilers"]:
        supersede(directx, out / name)
    verify(directx, "directx", pins["directx"])
    (out / "runtime").mkdir()
    shutil.copyfile(media["runtime"], out / "runtime/MSVCRT.DLL")
    for name, spec in pins["compilers"].items():
        verify(out / name, name, spec)
    verify(out, "linker_runtime", pins["linker_runtime"])


def pack(folder: Path, text: str, out: Path) -> None:
    """One folder as an archive that has the same bytes each time."""
    (folder / "TOOLCHAIN.txt").write_text(text)
    for path in folder.rglob("*"):
        path.chmod(0o755 if path.is_dir() else 0o644)
    folder.chmod(0o755)
    with (out / f"{folder.name}.tar.xz").open("wb") as target:
        tar = subprocess.Popen(["tar", "--sort=name", "--mtime=2026-12-25 00:00:00 UTC", "--owner=0", "--group=0",
                                "--numeric-owner", "--format=gnu", "-C", str(folder.parent), "-cf", "-", folder.name],
                               stdout=subprocess.PIPE)
        subprocess.run(["xz", "-T8", "-9"], stdin=tar.stdout, stdout=target, check=True)
        if tar.wait():
            raise SystemExit("tar failed")


def release(media: dict, out: Path) -> None:
    out.mkdir()
    with tempfile.TemporaryDirectory() as scratch:
        work = Path(scratch)
        cabinets, sp5 = work / "cabinets", work / "sp5"
        unpack(["7z", "x", "-y", f"-o{cabinets}", media["original-sp5"], "VS6sp5*.cab"])
        unpack(["cabextract", "-q", "-d", str(sp5), str(find(cabinets, "VS6sp51.cab"))])
        unpack(["7z", "x", "-y", f"-o{sp5}", media["original-sp5"], "-x!VS6sp5*.cab"])

        folder = work / "homm4-toolchain-vc6-sp5"
        base_tree(media["vc6-sp3"], folder / "msvc")
        for name in overlay(find(sp5, "vc98"), folder / "msvc"):
            print(f"msvc6-sp5: SP5 replaces {name}")
        shutil.copyfile(find(sp5, "msvcep.dll"), find(folder, "msvc/bin/c2.dll"))
        pack(folder, SP5_TEXT, out)
        shutil.copyfile(find(sp5, "os/system/msvcrt.dll"), out / "MSVCRT-6.00.8797.DLL")

        folder = work / "homm4-toolchain-directx-8.0"
        unpack(["7z", "x", "-y", f"-o{folder / 'directx'}", media["original-directx"], "include", "lib"])
        pack(folder, DIRECTX_TEXT, out)

        folder = work / "homm4-toolchain-vc6-rtm"
        (folder / "msvc/bin").mkdir(parents=True)
        for name, path in media["original-rtm"].items():
            shutil.copyfile(path, folder / "msvc/bin" / name)
        pack(folder, RTM_TEXT, out)


def main() -> None:
    request, out = json.loads(Path(sys.argv[2]).read_text()), Path(sys.argv[3])
    if sys.argv[1] == "release":
        release(request["media"], out)
    else:
        trees(request["pins"], request["media"], out)


if __name__ == "__main__":
    main()
