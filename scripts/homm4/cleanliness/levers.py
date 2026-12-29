"""homm4.cleanliness.levers - the forms that only the match speaks for, by the comment above their function.

    // Chosen for the match, not proven: ...            <- a form that a developer could have written; the comment is all it needs
    // FLAGGED FOR CLEANUP (accepted for 100%): ...     <- a lever, which has a row in docs/cleanup/levers.md too
    // FLAGGED FOR CLEANUP (a placeholder): ...         <- a body of ours for a function that LINK dropped; it has a row as well

    // FLAGGED FOR CLEANUP (accepted for 100%): ...     <- one flag
    VA(0x006e48e0, 0x1234)                              <- the address in the first column of its row
    bool t_x::f()                                       <- or, without a claim, the name there and the file's unit in the second

`homm4 debt` counts both. It and `homm4 build --fast` name a flag without a row and a row without a flag.
"""
from __future__ import annotations

import re
from functools import cache
from pathlib import Path
from typing import NamedTuple

from homm4.cleanliness import scan
from homm4.core import image
from homm4.core.project import ROOT

PAGE = ROOT / image.path("docs/cleanup/levers.md")
#: "The FLAGGED FOR CLEANUP note there" points to another flag.
FLAG = re.compile(r"//.*\bFLAGGED FOR CLEANUP\b(?!\s+note\b)")
CHOSEN = re.compile(r"//\s*Chosen for the match, not proven: ")
CLAIM = re.compile(r"\s*VA\((0x[0-9a-fA-F]+)")


class Flag(NamedTuple):
    file: str
    line: int
    text: str
    address: int | None
    below: str              # the first line of code under the comment and the claims
    last: int               # the line that closes the function


class Row(NamedTuple):
    address: int | None
    name: str               # what the first column names, without the class in front
    unit: str
    exact: int              # so many functions are exact by it: the one under the flag and those with an address in the third column.
    #                         0 for an #include that only puts a mark of the type information right

    def covers(self, flag: Flag) -> bool:
        if flag.address is not None:
            return self.address == flag.address
        return self.address is None and self.unit == Path(flag.file).stem and self.name in flag.below


@cache
def flags(mark: re.Pattern = FLAG) -> list[Flag]:
    """The places of FLAG or of CHOSEN."""
    found = []
    for path, text in scan.texts().items():
        if not mark.search(text):
            continue
        lines = text.split("\n")
        for at, line in enumerate(lines):
            if not mark.search(line):
                continue
            below, address = at + 1, None
            while below < len(lines) - 1 and re.match(r"\s*(//|#line\b|VA\(|$)", lines[below]):
                if claim := CLAIM.match(lines[below]):
                    address = int(claim[1], 16)
                below += 1
            indent = re.match(r"\s*", lines[below])[0]
            last = next((number for number in range(below, len(lines)) if re.match(rf"{indent}}}", lines[number])), below)
            found.append(Flag(str(path.relative_to(ROOT)), at + 1, line.strip(), address, lines[below], last + 1))
    return found


def over(file: str, line: int) -> Flag | None:
    """One of the two comments above the function in which the place stands. `homm4 debt` shows the place as kept by it."""
    return next((flag for flag in flags() + flags(CHOSEN) if flag.file == file and flag.line <= line <= flag.last), None)


def rows() -> list[Row]:
    if not image.IS_GAME and not PAGE.exists():  # a page starts with its first flag
        return []
    found = []
    for line in PAGE.read_text().split("\n"):
        if match := re.match(r"\| (none in Complete: )?(?:`(0x[0-9a-fA-F]+)` )?`([^`]+)` \| `(\w+)` \| ([^|]*)", line):
            lost, address, name, unit, what = match.groups()
            exact = 0 if lost else len({address, *re.findall(r"`(0x[0-9a-fA-F]{8})`", what)} - {None})
            found.append(Row(int(address, 16) if address else None, name.rpartition("::")[2], unit, exact))
    return found


def unpaired(units: list[str] | None = None) -> list[str]:
    """One line for each flag without a row and each row without a flag, of these units or of all."""
    there, listed, page = flags(), rows(), PAGE.relative_to(ROOT)
    return [f"{flag.file}:{flag.line}: the flag has no row in {page}" for flag in there
            if (units is None or Path(flag.file).stem in units) and not any(row.covers(flag) for row in listed)] + [
            f"{page}: {f'{row.address:#010x} ' if row.address else ''}{row.name} ({row.unit}) has no flag in the source" for row in listed
            if (units is None or row.unit in units) and not any(row.covers(flag) for flag in there)]
