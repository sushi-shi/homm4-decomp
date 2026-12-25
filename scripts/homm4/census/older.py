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

import capstone

from homm4.census import second_program
from homm4.census.second_program import Function, Program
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


def same_code(ours: Program, theirs: Program) -> set[int]:
    """The functions with the same bytes there whose calls lead to the same functions."""
    there, here = defaultdict(list), Counter(function.shape for function in ours.functions)
    for function in theirs.functions:
        there[function.shape].append(function)
    pairs = [(one, there[one.shape][0]) for one in ours.functions if here[one.shape] == 1 == len(there[one.shape])]
    votes: dict[int, Counter[int]] = defaultdict(Counter)
    for one, other in pairs:
        for mine, their in zip(one.fields, other.fields):
            votes[mine.place][their.place] += 1
    places = {place: count.most_common(1)[0][0] for place, count in votes.items()} | {one.rva: other.rva for one, other in pairs}

    def agrees(one: Function, other: Function) -> bool:
        return all(mine.kind != coff.REL32 or places.get(mine.place, their.place) == their.place
                   or 0 <= mine.place - one.rva == their.place - other.rva < len(one.code)
                   for mine, their in zip(one.fields, other.fields))

    return {one.rva for one in ours.functions if any(agrees(one, other) for other in there[one.shape])}


def write() -> int:
    paths = [Path(VIEW), *(ROOT / SPEC["inputs"][name]["path"] for name in VERSIONS.values())]
    if missing := [str(path) for path in paths if not path.is_file()]:
        raise SystemExit(f"[older] not there: {', '.join(missing)}; homm4 init stages the programs")
    with ProcessPoolExecutor(3) as pool:
        ours, *others = pool.map(second_program.read, paths)
        loose = [dict(zip((one.rva for one in program.functions), pool.map(without_offsets, program.functions, chunksize=500)))
                 for program in (ours, *others)]
    known = [(same_code(ours, program), set(codes.values())) for program, codes in zip(others, loose[1:])]
    rows = []
    for one in ours.functions:
        answers = ["same" if one.rva in same else "offsets" if loose[0][one.rva] in codes else "-" for same, codes in known]
        if answers != ["-"] * len(answers):
            rows.append((f"{one.rva:#x}", *answers))
    tsv.write(TABLE, ["rva", *VERSIONS], rows,
              "Functions of Complete that the programs of July 2002 (1.1) and October 2002 (2.2) have with the same code: homm4 debug-map "
              "--versions. What is not here has other code in both, or none.")
    print(f"[older] {len(rows)} of {len(ours.functions)} functions; " + ", ".join(
        f"{version}: {sum(row[at] == 'same' for row in rows)} the same, {sum(row[at] == 'offsets' for row in rows)} but for offsets"
        for at, version in enumerate(VERSIONS, 1)))
    return 0
