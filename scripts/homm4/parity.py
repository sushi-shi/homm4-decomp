"""homm4.parity - do the game's own readers and the ones in Rust find the same in every file of the game?

    archives --homm4-oracle pack-->    build/parity/<kind>.members
             --parity.exe-->           build/parity/<kind>.cxx     the objects of build/objdiff/base, linked
             --homm4-oracle fields-->  build/parity/<kind>.rust
             compared as text, line by line; the files stay when something differs

`cargo build --release` in tools/ comes first. The kinds are those of tools/parity/parity.cpp.
"""
from __future__ import annotations

import argparse
import subprocess
from itertools import zip_longest
from pathlib import Path

from homm4.compile import cc
from homm4.core import wine
from homm4.core.project import ROOT, SPEC, find_ci, includes, sources, toolchain

OUT = ROOT / "build/parity"
SOURCE = ROOT / "tools/parity/parity.cpp"
ORACLE = ROOT / "tools/target/release/homm4-oracle"
PROGRAM = OUT / "parity.exe"
SHOWN = 5


def tool(name: str, arguments: list[str], output: Path) -> None:
    """Run a program of the game's Visual C++ that writes `output`."""
    tree = toolchain(SPEC["toolchain"]["default"])
    search = ";".join(wine.windows(path) for path in (*includes(), tree / "include"))
    output.unlink(missing_ok=True)
    code, text = wine.run([str(find_ci(tree / "bin", name)), "/nologo", *arguments], cwd=OUT, outputs=[output],
                          INCLUDE=search, LIB=wine.windows(tree / "lib"))
    if code:
        raise SystemExit(f"[parity] {name}:\n{text}")


def link() -> None:
    """parity.exe from its one source and those of the game's objects that it needs."""
    OUT.mkdir(parents=True, exist_ok=True)
    for unit in sources():
        cc.compile_unit(unit, debug=False)
    objects = [cc.BASE / f"{unit}.obj" for unit in sources()]
    inputs = [SOURCE, *cc.headers(SOURCE), *objects]
    if PROGRAM.is_file() and all(path.stat().st_mtime < PROGRAM.stat().st_mtime for path in inputs):
        return
    (OUT / "game.rsp").write_text("\n".join(wine.windows(path) for path in objects))
    tool("lib.exe", ["/out:game.lib", "@game.rsp"], OUT / "game.lib")
    tool("cl.exe", ["/c", "/O2", "/GX", "/GR", "/MT", "/DNDEBUG", "/Foparity.obj", wine.windows(SOURCE)],
         OUT / "parity.obj")
    tool("link.exe", ["/out:parity.exe", "parity.obj", "game.lib"], PROGRAM)


def program(arguments: list[str], outputs: list[Path]) -> str:
    code, text = wine.run([str(PROGRAM), *arguments], cwd=OUT, outputs=outputs)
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


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 parity", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("data", nargs="+", type=Path, help="archives, or the folder with them")
    parser.add_argument("--kind", action="append", help="only this kind; can be repeated")
    args = parser.parse_args(argv)
    if not ORACLE.is_file():
        raise SystemExit("[parity] `cargo build --release` in tools/ makes homm4-oracle")
    link()
    known, failed = program([], []).split(), False
    for kind in args.kind or known:
        if kind not in known:
            raise SystemExit(f"[parity] tools/parity/parity.cpp has no reader for {kind}")
        pack, cxx, rust = (OUT / f"{kind}.{end}" for end in ("members", "cxx", "rust"))
        packed = int(oracle("pack", kind, str(pack), *map(str, args.data)))
        cxx.unlink(missing_ok=True)
        program([pack.name, cxx.name], [cxx])
        oracle("fields", str(pack), str(rust))
        members, lines, found = compare(kind)
        if members != packed:
            found.append(f"{packed} members in the pack, {members} read")
        print(f"[parity] {kind}: {members} members, {lines:,} fields, {len(found) or 'none'} different")
        print("".join(f"  {text}\n" for text in found[:SHOWN]), end="")
        failed |= bool(found)
        if not found:
            for file in (pack, cxx, rust):      # up to 2 GB
                file.unlink()
    return int(failed)
