"""homm4 init - prepare this checkout: programs, Wine prefix, a proof that it compiles.

    homm4 init [--exe FILE] [--chs-exe FILE] [--cht-exe FILE] [--force]

1. Copies each program of config/project.toml [inputs] to build/orig/ after
   checking size and SHA-256. The option, then its environment variable, then
   the copy that is there already.
2. Creates build/wineprefix (--force: again). It holds no state a compile
   depends on, but links with fixed names: C:\\Work\\include is this checkout's
   include/, and so on. They keep the length of a checkout's path out of the order
   in which VC6 emits functions. C:\\Work\\game, the folder the game was compiled
   in, holds the sources and the headers; `homm4 cc` keeps it up to date.
3. Compiles one C++ file with each compiler and reads the build number that
   the compiler wrote into the object. Visual C++ 5.0 writes none, and the C2
   of its first release has no build number in its resources either: there
   the SHA-256 of the compiler's files counts.

The compilers come with `nix develop` (HOMM4_TOOLCHAINS, HOMM4_MSVC5); nothing is downloaded here.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import struct
import sys
from pathlib import Path

from homm4.core import wine
from homm4.core.project import ROOT, SPEC, find_ci, toolchain


#: What stands in front of the version in the resources of a program.
VERSION_INFO = struct.pack("<I", 0xFEEF04BD)


def log(message: str) -> None:
    print(f"[init] {message}", flush=True)


def stage(row: dict, given: str | None) -> None:
    target = ROOT / row["path"]
    source = given or os.environ.get(row["env"]) or (target if target.is_file() else None)
    if source is None:
        if row.get("optional"):
            return
        raise SystemExit(f"[init] {row['name']}: give {row['option']} FILE or set {row['env']}")
    data = Path(source).expanduser().read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if (len(data), digest) != (row["size"], row["sha256"]):
        raise SystemExit(f"[init] {source} is not the {row['name']}: {len(data)} bytes, sha256 {digest}")
    if not target.is_file() or target.read_bytes() != data:
        target.parent.mkdir(parents=True, exist_ok=True)
        fresh = target.with_suffix(".new")
        fresh.write_bytes(data)
        fresh.replace(target)
    log(f"{row['name']}: {row['path']}")


def create_prefix(force: bool) -> None:
    if force and wine.PREFIX.exists():
        wine.server("-k")
        shutil.rmtree(wine.PREFIX)
    if not (wine.PREFIX / "system.reg").is_file():
        wine.PREFIX.mkdir(parents=True, exist_ok=True)
        log("creating build/wineprefix")
        wine.run(["wineboot", "--init"], cwd=ROOT, outputs=[wine.PREFIX / "drive_c/windows/system.ini"])
        wine.server("-k")            # it saves the registry and leaves; waiting for it takes its 60 idle seconds
    for name, place in wine.links().items():
        link = wine.PREFIX / "drive_c" / name
        link.parent.mkdir(parents=True, exist_ok=True)
        if not (link.is_symlink() and link.readlink() == place):
            link.unlink(missing_ok=True)
            link.symlink_to(place)


def build_number(obj: bytes) -> int | None:
    """The compiler build in the @comp.id symbol of a COFF object."""
    table, count = struct.unpack_from("<II", obj, 8)
    for at in range(table, table + 18 * count, 18):
        if obj[at:at + 8] == b"@comp.id":
            return struct.unpack_from("<I", obj, at + 8)[0] & 0xFFFF
    return None


def version(program: Path) -> str:
    """The version in the resources of a program, 11.00.7303."""
    data = program.read_bytes()
    minor, major, build = struct.unpack_from("<3H", data, data.index(VERSION_INFO) + 8)
    return f"{major}.{minor:02}.{build}"


def pinned_files(compiler: str, tree: Path, files: dict[str, str]) -> None:
    """A compiler that neither stamps its objects nor has a build number in its C2 is known by its files alone."""
    for relative, pinned in files.items():
        folder, _, name = relative.rpartition("/")
        if (actual := hashlib.sha256(find_ci(tree / folder, name).read_bytes()).hexdigest()) != pinned:
            raise SystemExit(f"[init] {relative} of {compiler} has the SHA-256 {actual}, config/project.toml says {pinned}")


def prove(compiler: str, row: dict) -> None:
    folder = ROOT / "build/probe"
    folder.mkdir(parents=True, exist_ok=True)
    source, obj = folder / "probe.cpp", folder / f"{compiler}.obj"
    source.write_text("#include <string>\nstd::string probe() { return std::string(3, 'h'); }\n")
    obj.unlink(missing_ok=True)
    tree = toolchain(compiler)
    code, text = wine.run([str(find_ci(tree / "bin", "cl.exe")), "/nologo", "/c", "/O2", "/GX", "/GR", "/MT",
                           f"/Fo{obj.name}", source.name], cwd=folder, outputs=[obj],
                          INCLUDE=wine.windows(tree / "include"))
    if code:
        raise SystemExit(f"[init] {compiler} does not compile:\n{text}")
    build = build_number(obj.read_bytes())
    if build != row.get("probe"):
        raise SystemExit(f"[init] {compiler} stamps build {build}, config/project.toml says {row.get('probe')}")
    if "version" in row and (actual := version(find_ci(tree / "bin", "c2.exe"))) != row["version"]:
        raise SystemExit(f"[init] the C2 of {compiler} has version {actual}, config/project.toml says {row['version']}")
    if build is None and "version" not in row:
        pinned_files(compiler, tree, row["files"])
    log(f"{compiler}: compiles, " + (f"build {build}" if build else f"version {row['version']}, which stamps nothing"
                                     if "version" in row else f"{len(row['files'])} files with the pinned SHA-256; it stamps nothing"))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 init", description=__doc__.splitlines()[0])
    for key, row in SPEC["inputs"].items():
        parser.add_argument(row["option"], dest=key, metavar="FILE", help=row["name"])
    parser.add_argument("--force", action="store_true", help="create the Wine prefix again")
    args = vars(parser.parse_args(argv))
    for key, row in SPEC["inputs"].items():
        stage(row, args[key])
    create_prefix(args["force"])
    for compiler, row in SPEC["toolchain"]["compilers"].items():
        prove(compiler, row)
    log("done. Next: `homm4 build --fast UNIT`, for example abbreviate_number")
    return 0


if __name__ == "__main__":
    sys.exit(main())
