"""homm4.vc6.places - where the named places of the compiler's DLLs lie in each build.

    config/vc6/names.tsv  config/vc6/builds.toml  the DLLs --match--> build/vc6/<compiler>/places.tsv

A row holds the address, how it was found, the bytes of the instructions there (`..` where an address
stands) and, for a constant, its value. Every other tool asks `place` and holds no address itself.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import struct
import tomllib
from collections import Counter
from dataclasses import astuple, dataclass, fields
from functools import cache
from pathlib import Path

from homm4.core import pe as pe_module
from homm4.core import tsv
from homm4.core.pe import Pe
from homm4.core.project import ROOT, find_ci, toolchain
from homm4.vc6 import match

CONFIG, OUT = ROOT / "config/vc6", ROOT / "build/vc6"
SPEC = tomllib.loads((CONFIG / "builds.toml").read_text())
KINDS = {"function", "site", "hook", "constant", "data", "dword"}
JUMP = 5                # the bytes of the jump that a hook writes


@dataclass(frozen=True)
class Place:
    name: str
    dll: str
    kind: str
    rva: int
    how: str            # `reference`, or the rule of homm4.vc6.match
    bytes: str          # hex of whole instructions, at least as long as a jump; `-` for data
    relative: bool      # one of these instructions is a call or jump, which cannot run elsewhere
    value: int | None


@cache
def dll(compiler: str, name: str) -> Pe:
    """A DLL of the toolchain, if it is the file that the addresses are about."""
    if compiler not in SPEC["builds"]:
        raise SystemExit(f"config/vc6/builds.toml has no build {compiler}")
    path = find_ci(toolchain(compiler) / "bin", name)
    found = hashlib.sha256(path.read_bytes()).hexdigest()
    if found != SPEC["builds"][compiler][name]:
        raise SystemExit(f"[vc6] {path} has the sha256 {found}, config/vc6/builds.toml has "
                         f"{SPEC['builds'][compiler][name]}")
    return Pe(path)


@cache
def code(compiler: str, name: str) -> match.Code:
    return match.Code(dll(compiler, name))


@cache
def names() -> list[dict[str, str]]:
    rows, seen = tsv.read(CONFIG / "names.tsv"), set()
    for row in rows:
        key = row["dll"], row["name"]
        if row["kind"] not in KINDS or key in seen or not row["name"].isidentifier():
            raise SystemExit(f"config/vc6/names.tsv: {row['dll']} {row['name']}: a second row or a bad kind")
        seen.add(key)
    return rows


# ---------------------------------------------------------------- one build
def pattern(text_: match.Code, item: int) -> str:
    """The bytes of the instructions from an item on, without addresses."""
    text, size = "", 0
    while size < JUMP:
        at, length = text_.at[item], text_.size[item]
        data = [f"{byte:02x}" for byte in text_.pe.read(at, length)]
        if text_.refers[item] is not None:
            site = next(site for site in range(at, at + length) if site in text_.relocated)
            data[site - at:site - at + 4] = [".."] * 4
        elif text_.jumps[item] is not None and length >= 5:
            data[-4:] = [".."] * 4
        text, size, item = text + "".join(data), size + length, item + 1
    return text


def relative(text: match.Code, item: int) -> bool:
    end = text.at[item] + JUMP
    while text.at[item] < end:
        if text.jumps[item] is not None:
            return True
        item += 1
    return False


def constant(text: match.Code, item: int) -> int:
    """The last number among the operands."""
    return int(re.findall(r"\b0x[0-9a-f]+|\b\d+\b", text.text[item])[-1], 0)


def find(pair: match.Match, row: dict[str, str]) -> Place:
    rva, kind, where = int(row["sp3"], 16), row["kind"], f"{row['dll']} {row['name']}"
    if not pair.a.pe.in_text(rva):
        if kind not in ("data", "dword"):
            raise SystemExit(f"config/vc6/names.tsv: {where} is not in the code")
        there = pair.data.get(rva)
        if there is None:
            raise SystemExit(f"[vc6] {where} {rva:#x}: " + (f"goes to several places, {dict(pair.split[rva])}"
                             if rva in pair.split else "no paired instruction refers to it"))
        return Place(row["name"], row["dll"], kind, there, "operands", "-", False,
                     pair.b.pe.dword(there) if kind == "dword" else None)
    found = pair.code(rva)
    if found is None:
        raise SystemExit(f"[vc6] {where} {rva:#x}: no such instruction in {pair.b.pe.path}")
    ours, theirs = pair.a.index[rva], pair.b.index[found[0]]
    place = Place(row["name"], row["dll"], kind, *found, pattern(pair.b, theirs), relative(pair.b, theirs),
                  constant(pair.b, theirs) if kind == "constant" else None)
    if kind == "hook":
        if place.bytes != pattern(pair.a, ours):
            raise SystemExit(f"[vc6] {where}: {pattern(pair.a, ours)} became {place.bytes} at {place.rva:#x}")
        inside = {place.rva + k for k in range(1, len(place.bytes) // 2)}
        if entered := sorted(inside & pair.b.targets):
            raise SystemExit(f"[vc6] {where}: a branch goes to {entered[0]:#x}, into the bytes of the hook")
    return place


def errors(text: match.Code) -> dict[int, tuple[str, int]]:
    """The internal compiler errors, `mov edx, LINE; mov ecx, FILE`: item -> (source file, line)."""
    found = {}
    for i in range(len(text.at) - 2):
        pair = {text.text[i][:9]: i, text.text[i + 1][:9]: i + 1}
        line, file = pair.get("mov edx, "), pair.get("mov ecx, ")
        if line is None or file is None or text.refers[line] is not None or text.refers[file] is None \
                or text.pe.in_text(text.refers[file]) or not re.match(r"(call|jmp) T", text.text[i + 2]):
            continue
        name = text.pe.cstring(text.refers[file]).decode("latin-1")
        if re.search(r"\.(c|h|cpp|cxx)$", name, re.I):
            found[line] = name.rsplit("\\", 1)[-1], constant(text, line)
    return found


def check_errors(pair: match.Match) -> str:
    """An error keeps its source file, and the lines of a file keep their order: no name was used to pair them."""
    ours, theirs = errors(pair.a), errors(pair.b)
    paired = [(ours[i], theirs.get(pair.there[i])) for i in ours if pair.there[i] is not None]
    wrong = [f"{a} -> {b}" for a, b in paired if b is None or a[0] != b[0]]
    lines = {}
    for a, b in paired:
        lines.setdefault(a[0], []).append((a[1], b[1] if b else 0))
    wrong += [f"{file}: lines out of order" for file, rows in lines.items()
              if [b for _, b in sorted(rows)] != sorted(b for _, b in rows)]
    if wrong or not paired:
        raise SystemExit("[vc6] internal errors that do not agree:\n  " + ("\n  ".join(wrong) or "none was found"))
    return (f"{len(ours)} internal errors, {len(paired)} paired: all in the same source file, "
            f"{sum(a == b for a, b in paired)} with the same line")


# ---------------------------------------------------------------- the tables
def _key() -> str:
    inputs = [CONFIG / "names.tsv", CONFIG / "builds.toml", Path(__file__), Path(match.__file__),
              Path(pe_module.__file__)]
    return "".join(f"{hashlib.sha256(path.read_bytes()).hexdigest()} {path.relative_to(ROOT)}\n" for path in inputs)


def make() -> None:
    """Write places.tsv of every build."""
    reference, key = SPEC["reference"], _key()
    for compiler, files in SPEC["builds"].items():
        found = []
        for name in files:
            pair = match.Match(code(reference, name), code(compiler, name))
            rows = [row for row in names() if row["dll"] == name]
            places_ = [find(pair, row) for row in rows]
            taken = {place.rva for place in places_}
            if len(taken) != len(places_):
                raise SystemExit(f"[vc6] {compiler} {name}: two names have one address")
            found += places_
            paired = sum(j is not None for j in pair.there)
            kinds = Counter(place.kind for place in places_)
            print(f"[vc6] {compiler} {name}: {len(places_)} of {len(rows)} names found, "
                  f"{kinds['hook']} of them hooks; {paired:,} of {len(pair.there):,} instructions paired")
            if name == "C2.DLL":
                print(f"[vc6]   {check_errors(pair)}")
        tsv.write(OUT / compiler / "places.tsv", [field.name for field in fields(Place)],
                  [(p.name, p.dll, p.kind, f"{p.rva:#x}", p.how, p.bytes, int(p.relative), "-" if p.value is None else p.value)
                   for p in found], banner="Made by `homm4 vc6 places`.")
        (OUT / compiler / "places.key").write_text(key)


@cache
def places(compiler: str) -> dict[tuple[str, str], Place]:
    """Every place of a build by DLL and name. The DLLs are checked each time, the table is made when it is old."""
    for name in SPEC["builds"].get(compiler, {None: None}):
        dll(compiler, name)
    record = OUT / compiler / "places.key"
    if not record.is_file() or record.read_text() != _key():
        make()
    return {(row["dll"], row["name"]): Place(row["name"], row["dll"], row["kind"], int(row["rva"], 16), row["how"],
                                             row["bytes"], row["relative"] == "1", None if row["value"] == "-" else int(row["value"]))
            for row in tsv.read(OUT / compiler / "places.tsv")}


def place(compiler: str, dll_: str, name: str) -> Place:
    found = places(compiler).get((dll_, name))
    if found is None:
        raise SystemExit(f"config/vc6/names.tsv has no {name} in {dll_}")
    return found


def run(args: argparse.Namespace) -> int:
    make()
    reference = places(SPEC["reference"])
    for compiler in SPEC["builds"]:
        for key, found in places(compiler).items():
            if found.value != reference[key].value:
                print(f"[vc6] {compiler} {found.dll} {found.name}: {found.value}, "
                      f"in {SPEC['reference']} {reference[key].value}")
    return 0
