"""homm4.core.shared - what is computed from texts alone, kept once for all checkouts.

    the texts that a result comes from --> their hash --> build/shared/KIND/NAME.HASH.json of the checkout with the main branch

Two checkouts with the same text have the same hash, so only the first one computes it, and a checkout that changes a file leaves the
results of the others alone. Whoever makes a hash puts in everything that the result depends on, the program that computes it too.
"""
from __future__ import annotations

import hashlib
import json
import os
import subprocess
import time
from collections.abc import Callable, Iterable
from functools import cache
from pathlib import Path

from homm4.core.project import ROOT

MAIN = "refs/heads/decomp-complete-3.0"
#: Seconds until a result that nobody has asked for goes away, when another one of its name comes.
AGE = 7 * 24 * 3600


@cache
def main_checkout() -> Path:
    """The checkout that has the main branch, or this one."""
    text = subprocess.run(["git", "-C", str(ROOT), "worktree", "list", "--porcelain"], capture_output=True, text=True, check=True).stdout
    for block in text.split("\n\n"):
        lines = block.splitlines()
        if f"branch {MAIN}" in lines:
            return Path(lines[0].removeprefix("worktree "))
    return ROOT


@cache
def folder(kind: str) -> Path:
    return main_checkout() / "build/shared" / kind


def digest(parts: Iterable[bytes]) -> str:
    """Each part with its length, so that no two lists give the same bytes."""
    whole = hashlib.sha256()
    for part in parts:
        whole.update(len(part).to_bytes(8, "little") + part)
    return whole.hexdigest()


def kept(kind: str, name: str, hash_: str, make: Callable[[], object]) -> object:
    """The result for this hash. The paths in it begin at the checkout, whichever that is."""
    path = folder(kind) / f"{name}.{hash_[:24]}.json"
    try:
        found = json.loads(path.read_text())
        os.utime(path)
        return found
    except FileNotFoundError:
        pass
    text = json.dumps(make(), separators=(",", ":")).replace(f"{ROOT}/", "")
    path.parent.mkdir(parents=True, exist_ok=True)
    fresh = path.with_name(f".{path.name}.{os.getpid()}.new")
    fresh.write_text(text)
    fresh.replace(path)                 # another checkout may read or write the same one now
    for old in path.parent.glob(f"{name}.*.json"):
        try:
            if time.time() - old.stat().st_mtime > AGE:
                old.unlink()
        except FileNotFoundError:       # somebody else took it away
            pass
    return json.loads(text)
