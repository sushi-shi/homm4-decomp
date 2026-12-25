"""homm4.census.older - which functions of Complete have the same code in the programs of July (1.1) and October 2002 (2.2).

    heroes4.exe, chs-1.1, us-2.2 -- second_program.read --> the same instructions? --> config/retail/older-versions.tsv

The debug build is of 28 October 2002. What stands before and after it with one code had one text in it, too.

    same        every byte but the addresses, and the equal functions around agree about where these lead
    offsets     the same instructions and registers; members lie at other offsets, as in a class that grew
"""
from __future__ import annotations

import hashlib
import re
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from typing import NamedTuple

import capstone

from homm4.census import second_program
from homm4.census.second_program import Function
from homm4.core import coff, tsv
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC

TABLE = ROOT / "config/retail/older-versions.tsv"
VERSIONS = {"1.1": "chs-1_1", "2.2": "us-2_2"}
#: A member behind a pointer: its offset may differ.
MEMBER = re.compile(r"\[(e(?:ax|bx|cx|dx|si|di))((?: \+ e\w\w(?:\*\d)?)?) [+-] (?:0x[0-9a-f]+|\d+)\]")
LAST_NUMBER = re.compile(r"0x[0-9a-f]+$|\b0$")


def without_offsets(function: Function) -> bytes:
    """A checksum of the instructions without addresses and offsets of members."""
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    decoder.skipdata = True
    fields = {field.offset for field in function.fields}
    steps = list(decoder.disasm_lite(function.code, 0))
    index, lines = {at: number for number, (at, *_) in enumerate(steps)}, []
    for at, size, mnemonic, operands in steps:
        operands = MEMBER.sub(r"[\1\2]", operands)
        if any(at <= field < at + size for field in fields):
            operands = "@" if mnemonic == "call" else LAST_NUMBER.sub("@", operands)
        elif mnemonic[0] == "j" and operands.startswith("0x"):
            operands = f"#{index.get(int(operands, 16), -1)}"
        lines.append(f"{mnemonic} {operands}")
    return hashlib.md5("\n".join(lines).encode()).digest()


class Code(NamedTuple):
    """What is left of a function for the comparison."""
    exact: bytes                    # a checksum of its bytes without the addresses
    loose: bytes                    # and of its instructions without the offsets
    size: int
    leads: tuple[tuple[int, int], ...]      # kind and place of each address in it


def codes(path: Path) -> dict[int, Code]:
    return {one.rva: Code(hashlib.md5(repr(one.shape).encode()).digest(), without_offsets(one), len(one.code),
                          tuple((field.kind, field.place) for field in one.fields)) for one in second_program.read(path).functions}


def same_code(ours: dict[int, Code], theirs: dict[int, Code]) -> set[int]:
    """The functions with the same bytes there whose calls lead to the same functions."""
    there, here = defaultdict(list), Counter(one.exact for one in ours.values())
    for rva, one in theirs.items():
        there[one.exact].append(rva)
    pairs = {rva: there[one.exact][0] for rva, one in ours.items() if here[one.exact] == 1 == len(there[one.exact])}
    votes: dict[int, Counter[int]] = defaultdict(Counter)
    for rva, other in pairs.items():
        for (_, mine), (_, their) in zip(ours[rva].leads, theirs[other].leads):
            votes[mine][their] += 1
    places = {place: count.most_common(1)[0][0] for place, count in votes.items()} | pairs

    def agrees(rva: int, other: int) -> bool:
        return all(kind != coff.REL32 or places.get(mine, their) == their or 0 <= mine - rva == their - other < ours[rva].size
                   for (kind, mine), (_, their) in zip(ours[rva].leads, theirs[other].leads))

    return {rva for rva, one in ours.items() if any(agrees(rva, other) for other in there[one.exact])}


def write() -> int:
    paths = [Path(VIEW), *(ROOT / SPEC["inputs"][name]["path"] for name in VERSIONS.values())]
    if missing := [str(path) for path in paths if not path.is_file()]:
        raise SystemExit(f"[older] not there: {', '.join(missing)}; homm4 init stages the programs")
    # A program takes gigabytes while it is read: one after the other, each in a process of its own.
    with ProcessPoolExecutor(1, max_tasks_per_child=1) as pool:
        ours, *others = pool.map(codes, paths)
    known = [(same_code(ours, theirs), {one.loose for one in theirs.values()}) for theirs in others]
    rows = []
    for rva, one in sorted(ours.items()):
        answers = ["same" if rva in same else "offsets" if one.loose in loose else "-" for same, loose in known]
        if answers != ["-"] * len(answers):
            rows.append((f"{rva:#x}", *answers))
    tsv.write(TABLE, ["rva", *VERSIONS], rows,
              "Functions of Complete that the programs of July 2002 (1.1) and October 2002 (2.2) have with the same code: homm4 debug-map\n"
              "--versions. What is not here has other code in both, or none.")
    print(f"[older] {len(rows)} of {len(ours)} functions; " + ", ".join(
        f"{version}: {sum(row[at] == 'same' for row in rows)} the same, {sum(row[at] == 'offsets' for row in rows)} but for offsets"
        for at, version in enumerate(VERSIONS, 1)))
    return 0
