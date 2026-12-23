"""homm4.core.project - this checkout and its config/project.toml, read once."""
from __future__ import annotations

import os
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SPEC = tomllib.loads((ROOT / "config/project.toml").read_text())


def toolchain(compiler: str) -> Path:
    """The {bin,include,lib,mfc} tree of a compiler named in config/project.toml."""
    if compiler not in SPEC["toolchain"]["compilers"]:
        raise SystemExit(f"config/project.toml has no [toolchain.compilers.{compiler}]")
    trees = os.environ.get("HOMM4_TOOLCHAINS")
    if not trees:
        raise SystemExit("HOMM4_TOOLCHAINS is not set: run inside `nix develop`")
    return Path(trees) / compiler


def find_ci(directory: Path, name: str) -> Path:
    """The file of this name in any case: the discs spell names in capitals."""
    for path in directory.iterdir():
        if path.name.lower() == name.lower():
            return path
    raise FileNotFoundError(f"{name} is not in {directory}")
