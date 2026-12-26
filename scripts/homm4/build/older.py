"""homm4.build.older - which of our functions have the same code in the programs of March (1.0), July (1.1) and October 2002 (2.2).

    our source --+-- /Gr, without the precompiled header --> fastcall.compile_unit -------> 1.0, 1.1
                 +-- the game's flags ---------------------> build/objdiff/base ----------> 2.2
                                                                     |                       |
                                                                functions of ours    second_program.read
                                                                     +------ the same? ------+--> config/retail/older-versions.tsv

Our text and not Complete's bytes are compared, because 1.0 and 1.1 were compiled with other flags: with /Gr a function that is no member
takes its first two arguments in registers, and so does each of its callers. The debug build is of 28 October 2002. What stands before and
after it with the code of our text had this text in it, too.

    same        every byte but the addresses, and the equal functions around agree about where its calls lead
    offsets     the same instructions and registers; members lie at other offsets, as in a class that grew
    short       the same bytes, but fewer than ANCHOR without the addresses, and no call that others confirm: it can be another function
"""
from __future__ import annotations

import hashlib
import re
from collections import Counter, defaultdict
from collections.abc import Callable, Iterable
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path
from typing import NamedTuple

import capstone

from homm4 import model
from homm4.build import fastcall
from homm4.census import second_program
from homm4.compile import cc
from homm4.core import coff, tables, tsv
from homm4.core.project import ROOT, SPEC

TABLE = ROOT / "config/retail/older-versions.tsv"


def as_the_game(unit: str) -> Path:
    """Our object of the unit with the game's flags, up to date."""
    cc.compile_unit(unit, debug=False)
    return cc.BASE / f"{unit}.obj"


#: Program -> its row in config/project.toml, and our object of a unit with its flags.
VERSIONS: dict[str, tuple[str, Callable[[str], Path]]] = {
    "1.0": ("ru-1_0", fastcall.compile_unit),
    "1.1": ("chs-1_1", fastcall.compile_unit),
    "2.2": ("us-2_2", as_the_game),
}
SAME, OFFSETS, SHORT, NO = ANSWERS = ("same", "offsets", "short", "-")
#: Shorter code is alike by chance.
ANCHOR = fastcall.ANCHOR
#: Compiles at the same time; each is a program under Wine.
JOBS = 4
#: A symbol without a place in the program.
ABSOLUTE = "__except_list"
#: A member behind a pointer: its offset may differ.
MEMBER = re.compile(r"\[(e(?:ax|bx|cx|dx|si|di))((?: \+ e\w\w(?:\*\d)?)?) [+-] (?:0x[0-9a-f]+|\d+)\]")
LAST_NUMBER = re.compile(r"0x[0-9a-f]+$|\b0$")


class Code(NamedTuple):
    """What is left of a function for the comparison."""
    exact: bytes                                    # a checksum of its bytes without the addresses
    loose: bytes                                    # and of its instructions without the offsets, too
    fixed: int                                      # its bytes that belong to no address
    calls: tuple[int | str, ...]                    # what its calls lead to


def without_offsets(code: bytes, fields: set[int]) -> bytes:
    """A checksum of the instructions without addresses and offsets of members."""
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    decoder.skipdata = True
    steps = list(decoder.disasm_lite(code, 0))
    index, lines = {at: number for number, (at, *_) in enumerate(steps)}, []
    for at, size, mnemonic, operands in steps:
        operands = MEMBER.sub(r"[\1\2]", operands)
        if any(at <= field < at + size for field in fields):
            operands = "@" if mnemonic == "call" else LAST_NUMBER.sub("@", operands)
        elif mnemonic[0] == "j" and operands.startswith("0x"):
            operands = f"#{index.get(int(operands, 16), -1)}"
        lines.append(f"{mnemonic} {operands}")
    return hashlib.md5("\n".join(lines).encode()).digest()


def checksum(code: bytes, fields: Iterable[tuple[int, int, int | str]]) -> bytes:
    """Of the bytes of a function whose fields are zero: (offset, kind, what it leads to)."""
    return hashlib.md5(repr((bytes(code), [(at, kind) for at, kind, _ in fields])).encode()).digest()


def code_of(code: bytes, fields: Iterable[tuple[int, int, int | str]]) -> Code:
    fields = tuple(fields)
    return Code(checksum(code, fields), without_offsets(code, {at for at, *_ in fields}), len(code) - 4 * len(fields),
                tuple(place for _, kind, place in fields if kind == coff.REL32))


def program(name: str) -> dict[int, Code]:
    """The functions of a staged program by their RVA."""
    return {one.rva: code_of(one.code, one.fields) for one in second_program.read(ROOT / SPEC["inputs"][name]["path"]).functions}


def ours(objects: Callable[[str], Path]) -> dict[str, dict[bytes, Code]]:
    """The functions of our objects, each with its codes. A function of a header is in many objects, as a rule with one code; two units can
    have a static function of one name. The numbered functions of the compiler, _$E12, belong to no text and are left out."""
    found: dict[str, dict[bytes, Code]] = defaultdict(dict)
    for unit in tables.game_units():
        for name, one in fastcall.functions(objects(unit)).items():
            if name.startswith("_$"):
                continue
            name, code, fields = model.plain(name), bytearray(one.code), []
            for at, kind, symbol, addend in one.fields:
                if kind == coff.REL32 and model.plain(symbol) == name:    # it calls itself: in the program that is no address
                    code[at:at + 4] = (addend - at - 4).to_bytes(4, "little", signed=True)
                elif symbol != ABSOLUTE:
                    fields.append((at, kind, model.plain(symbol)))
            if (exact := checksum(code, fields)) not in found[name]:
                found[name][exact] = code_of(bytes(code), fields)
    return found


def compare(mine: dict[str, dict[bytes, Code]], theirs: dict[int, Code]) -> dict[str, str]:
    """Function of ours -> one of ANSWERS."""
    there, here = defaultdict(list), Counter(exact for codes in mine.values() for exact in codes)
    for rva, one in theirs.items():
        there[one.exact].append(rva)
    votes: dict[int | str, Counter[int]] = defaultdict(Counter)
    for name, codes in mine.items():
        for one in codes.values():
            if here[one.exact] == 1 == len(there[one.exact]) and one.fixed >= ANCHOR:
                for symbol, place in [(name, there[one.exact][0]), *zip(one.calls, theirs[there[one.exact][0]].calls)]:
                    votes[symbol][place] += 1
    loose = {one.loose for one in theirs.values()}

    def agree(symbol: int | str, place: int) -> bool:
        return symbol not in votes or 2 * votes[symbol][place] >= max(votes[symbol].values())

    def answer(name: str, one: Code) -> str:
        fitting = [rva for rva in there[one.exact] if all(map(agree, one.calls, theirs[rva].calls))]
        if fitting:
            known = name in votes and any(agree(name, rva) for rva in fitting) or any(symbol in votes for symbol in one.calls)
            return SAME if known or one.fixed >= ANCHOR else SHORT
        return OFFSETS if one.fixed >= ANCHOR and one.loose in loose else NO

    return {name: min((answer(name, one) for one in codes.values()), key=ANSWERS.index) for name, codes in mine.items()}


def answers(version: str) -> dict[str, str]:
    """Function of ours -> how the program has it."""
    row, objects = VERSIONS[version]
    return compare(ours(objects), program(row))


def write() -> int:
    programs = [ROOT / SPEC["inputs"][row]["path"] for row, _ in VERSIONS.values()]
    if missing := [str(path.relative_to(ROOT)) for path in programs if not path.is_file()]:
        raise SystemExit(f"[older] not there: {', '.join(missing)}; homm4 init stages the programs")
    units = tables.game_units()
    for objects in dict.fromkeys(objects for _, objects in VERSIONS.values()):
        objects(units[0])                       # the precompiled header of all comes with the first
        with ThreadPoolExecutor(JOBS) as pool:
            list(pool.map(objects, units))
    # A program takes gigabytes while it is read: one after the other, each in a process of its own.
    with ProcessPoolExecutor(1, max_tasks_per_child=1) as pool:
        found = list(pool.map(answers, VERSIONS))
    names = [row for row in tsv.read(model.OUTPUT) if row["kind"] == "function"]
    addresses, rows = {model.plain(row["name"]): int(row["rva"], 16) for row in names}, []
    for name in found[0].keys() | found[-1].keys():
        row = tuple(one.get(name, NO) for one in found)
        # Of a function without an address in Complete nothing says whose the few bytes are.
        if set(row) - ({NO} if name in addresses else {NO, SHORT}):
            rows.append((f"{addresses[name]:#x}" if name in addresses else name, *row))
    rows.sort(key=lambda row: (0, int(row[0], 16), "") if row[0].startswith("0x") else (1, 0, row[0]))
    tsv.write(TABLE, ["function", *VERSIONS], rows,
              "Functions of ours whose code the programs of March (1.0), July (1.1) and October 2002 (2.2) have, by the RVA in Complete or, without\n"
              "one, by the name: homm4 debug-map --versions. What is not here has other code in all of them, or none.")
    print(f"[older] {len(rows)} functions; " + "; ".join(
        f"{version}: " + ", ".join(f"{sum(row[at] == what for row in rows)} {what}" for what in ANSWERS[:-1]) for at, version in enumerate(VERSIONS, 1)))
    return 0
