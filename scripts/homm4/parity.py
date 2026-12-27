"""homm4.parity - do the game's own readers and the ones in Rust find the same in every file of the game?

    archives --homm4-oracle fields--> build/parity/<kind>.rust, and the files that have the kind
             --parity.exe-->          build/parity/<kind>.cxx     the objects of build/objdiff/base, linked with the game's libraries
             compared as text, line by line; the files stay when something differs

`cargo build --release` in tools/ comes first. The kinds are those of tools/parity/parity.cpp.
"""
from __future__ import annotations

import argparse
import shutil
import subprocess
from concurrent.futures import ThreadPoolExecutor
from itertools import zip_longest
from pathlib import Path

from homm4.build import link as game
from homm4.build import vendor
from homm4.compile import cc
from homm4.core import tables, wine
from homm4.core.project import ROOT

OUT = ROOT / "build/parity"
SOURCE = ROOT / "tools/parity/parity.cpp"
ORACLE = ROOT / "tools/target/release/homm4-oracle"
PROGRAM = OUT / "parity.exe"
SHOWN = 5
TOGETHER = 4         # kinds at a time, each with one reader after the other
LIMIT = 1200         # seconds for the largest kind on a machine that is busy with other things


def link() -> None:
    """parity.exe from its one source and those of the game's objects that it needs."""
    OUT.mkdir(parents=True, exist_ok=True)
    for unit in tables.game_units():
        cc.compile_unit(unit, debug=False)
    objects = [cc.BASE / f"{unit}.obj" for unit in tables.game_units()]
    inputs = [SOURCE, *cc.headers(SOURCE), *objects]
    if PROGRAM.is_file() and all(path.stat().st_mtime < PROGRAM.stat().st_mtime for path in inputs):
        return
    libraries = vendor.command(game.LIBRARIES, {"zlib", *vendor.libraries(OUT)})
    for dll in vendor.DLLS:                 # Windows wants the DLLs of Bink and Miles beside the program. These have empty functions.
        shutil.copyfile(OUT / "imports" / dll, OUT / dll)
    (OUT / "game.rsp").write_text("\n".join(wine.windows(path) for path in objects))
    wine.tool("lib.exe", ["/out:game.lib", "@game.rsp"], OUT / "game.lib")
    wine.tool("cl.exe", ["/c", "/O2", "/GX", "/GR", "/MT", "/DNDEBUG", "/Foparity.obj", wine.windows(SOURCE)],
              OUT / "parity.obj")
    (OUT / "parity.rsp").write_text("\n".join(["/subsystem:console", "/out:parity.exe", "parity.obj", "game.lib",
                                                *(name for name in libraries if name != "zlib.lib")]))
    wine.tool("link.exe", ["@parity.rsp"], PROGRAM)


def program(arguments: list[str], outputs: list[Path]) -> str:
    code, text = wine.run([str(PROGRAM), *arguments], cwd=OUT, outputs=outputs, limit=LIMIT)
    if code:
        raise SystemExit(f"[parity] parity.exe {' '.join(arguments)}:\n{text}")
    return text


def oracle(*arguments: str) -> str:
    done = subprocess.run([ORACLE, *arguments], capture_output=True, text=True, check=False)
    if done.returncode:
        raise SystemExit(f"[parity] homm4-oracle {' '.join(arguments)}:\n{done.stderr}")
    return done.stdout


def compare(kind: str) -> tuple[int, int, list[str]]:
    """Members, lines, and the first line of each member that differs."""
    members, lines, name, found = 0, 0, "", {}
    with (OUT / f"{kind}.cxx").open() as game, (OUT / f"{kind}.rust").open() as rust:
        for ours, theirs in zip_longest(game, rust, fillvalue="(the end)\n"):
            lines += 1
            if ours.startswith("@ "):
                members, name = members + 1, ours[2:].strip()
            if ours != theirs:
                found.setdefault(name, f"{name}\n    game {ours.strip()[:150]}\n    Rust {theirs.strip()[:150]}")
                if ours.startswith("@ ") or theirs.startswith("@ "):
                    break                       # the two no longer stand at the same member
    return members, lines, list(found.values())


def check(kind: str, data: list[Path]) -> tuple[str, bool]:
    """What to print about a kind, and whether both readers agree."""
    cxx, rust, files = (OUT / f"{kind}.{end}" for end in ("cxx", "rust", "files"))
    used = oracle("fields", kind, str(rust), *map(str, data)).splitlines()
    files.write_text("".join(f"{wine.windows(path)}\n" for path in used))
    cxx.unlink(missing_ok=True)
    try:
        program([kind, files.name, cxx.name], [cxx])
    except wine.WineError as error:
        return f"[parity] {kind}: NOT COMPARED: {error}", False
    members, lines, found = compare(kind)
    if not found:
        for file in (cxx, rust, files):     # up to 1 GB
            file.unlink()
    head = f"[parity] {kind}: {members:,} members, {lines:,} fields, {len(found) or 'none'} different"
    return "\n".join([head, *(f"  {text}" for text in found[:SHOWN])]), not found


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 parity", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("data", nargs="+", type=Path, help="files of the game, or folders with them")
    parser.add_argument("--kind", action="append", help="only this kind; can be repeated")
    args = parser.parse_args(argv)
    if not ORACLE.is_file():
        raise SystemExit("[parity] `cargo build --release` in tools/ makes homm4-oracle")
    link()
    known = program([], []).split()
    kinds = args.kind or known
    for kind in kinds:
        if kind not in known:
            raise SystemExit(f"[parity] tools/parity/parity.cpp has no reader for {kind}")
    agree = []
    with ThreadPoolExecutor(TOGETHER) as pool:
        for text, same in pool.map(lambda kind: check(kind, args.data), kinds):
            print(text, flush=True)
            agree.append(same)
    return int(not all(agree))
