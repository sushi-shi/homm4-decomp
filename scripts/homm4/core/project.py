"""homm4.core.project - this checkout and its config/project.toml, read once."""
from __future__ import annotations

import os
import tomllib
from dataclasses import dataclass
from functools import cache
from pathlib import Path

from homm4.core import image

ROOT = Path(__file__).resolve().parents[3]
SPEC = tomllib.loads((ROOT / "config/project.toml").read_text())
#: The units of the selected image, with their flags.
MANIFEST = ROOT / image.path("config/units.toml")


def trees() -> Path:
    """The folder with the trees of the original tools."""
    if not (folder := os.environ.get("HOMM4_TOOLCHAINS")):
        raise SystemExit("HOMM4_TOOLCHAINS is not set: run inside `nix develop`")
    return Path(folder)


def toolchain(compiler: str) -> Path:
    """The {bin,include,lib,mfc} tree of a compiler named in config/project.toml."""
    if (row := SPEC["toolchain"]["compilers"].get(compiler)) is None:
        raise SystemExit(f"config/project.toml has no [toolchain.compilers.{compiler}]")
    if "env" not in row:
        return trees() / compiler
    if not (folder := os.environ.get(row["env"])):
        raise SystemExit(f"{row['env']} is not set, the tree of {compiler}: run inside `nix develop`")
    return Path(folder)


def directx() -> Path:
    """The {include,lib} tree of the DirectX SDK."""
    return trees() / SPEC["toolchain"]["directx"]["folder"]


@dataclass(frozen=True)
class Source:
    """A row of config/units.toml: a unit that has source."""
    unit: str
    path: Path
    flags: tuple[str, ...]
    debug_flags: tuple[str, ...]        # those of the debug build of October 2002
    compiler: str


@cache
def sources() -> dict[str, Source]:
    table = tomllib.loads(MANIFEST.read_text())
    found = {}
    for row in table.get("unit", []):
        if row["unit"] in found:
            raise SystemExit(f"{MANIFEST.relative_to(ROOT)} names {row['unit']} twice")
        path = ROOT / row["source"]
        if not path.is_file():
            raise SystemExit(f"{MANIFEST.relative_to(ROOT)}: {row['source']} does not exist")
        found[row["unit"]] = Source(row["unit"], path, tuple(table["flags"][row["flags"]]),
                                    tuple(table["flags"][table["debug"][row["flags"]]]),
                                    row.get("compiler", SPEC["toolchain"]["default"]))
    return found


@cache
def includes() -> list[Path]:
    """The project's include directories, in the order the compiler searches them."""
    table = tomllib.loads(MANIFEST.read_text())
    return [ROOT / path for path in table["build"]["includes"]]


@cache
def toolchain_includes(compiler: str) -> list[str]:
    """Extra folders below this compiler's root. The editor uses MFC, while SmartHeap's VC5 has no MFC tree."""
    return tomllib.loads(MANIFEST.read_text())["build"].get("toolchain_includes", {}).get(compiler, [])


def fetched_includes() -> dict[str, Path]:
    """The image's headers that are not ours to publish (homm4.core.fetched): folder on drive C: -> where `homm4 init` put it."""
    if (row := image.pin().get("headers")) is None:
        return {}
    if not (ROOT / row["path"]).is_dir():
        raise SystemExit(f"the {row['name']} are not here: `{image.command()} init` fetches them")
    return {drive: ROOT / row["path"] / folder for drive, folder in row["drive"].items()}


def find_ci(directory: Path, name: str) -> Path:
    """The file of this name in any case: the discs spell names in capitals."""
    for path in directory.iterdir():
        if path.name.lower() == name.lower():
            return path
    raise FileNotFoundError(f"{name} is not in {directory}")
