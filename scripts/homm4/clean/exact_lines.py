"""homm4.clean.exact_lines - what the exact build puts back into its copies of the files.

A clean file gives the same code, but Visual C++ 6.0 can write some functions of it in another order. Two things decide that:

- The compiler writes the number of a statement's line into its intermediate code, in one byte up to 127 and in three from 128 on. With
  a precompiled header the place in that code decides which function comes first. A clean file is shorter, so statements that stand behind
  line 127 with us can stand in front of it there. It seldom shows: of 167 units only compressed_filter needs the empty lines.
- va.h: that precompiled.h reads one file more changes two functions, whatever the file contains (leech_impact, create_garrison_window).

    ours            clean               exact build
    | // comment    |                   |
    | VA(...)       +-- line 90: a();   |
    +-- 127 --      |                   +-- 127 --        38 empty lines in front of line 90
    | 128: a();     +-- 127 --          | 128: a();

Which files need this is measured: `homm4 clean --without-lines --verify` builds the tree without any of it and writes the files
that a unit with another object reads into config/exact/clean-lines.tsv. As long as that table is missing, every file gets its lines.
"""
from __future__ import annotations

import re
from pathlib import Path

from homm4.clean import comments
from homm4.core import image, tsv
from homm4.core.project import ROOT, includes, sources

#: The first number that takes three bytes.
LONG = 128
LINE = re.compile(r"[ \t]*#[ \t]*line[ \t]+(\d+)")
#: The header of the claims, `VA(address, size)` and `DATA_AT(address)`. Only the exact build has a copy, cmake/va.h.
VA_H = re.compile(r'[ \t]*#[ \t]*include[ \t]*"(?:\.\./\.\./include/game/)?va\.h"[ \t]*')
CLAIM = re.compile(r"([ \t]*)(?:VA|DATA_AT)\([^()\n]*\)[ \t]*")
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.M)
GAME, EDITOR = ROOT / "config/exact/clean-lines.tsv", ROOT / "config/exact/editor/clean-lines.tsv"
NEEDED = GAME if image.IS_GAME else EDITOR
NEEDED_HEAD = """GENERATED: `homm4 clean --without-lines --verify` makes it again. The files of the source branch whose copies in its exact
build get empty lines, or the include of va.h (homm4.clean.exact_lines): those that `unit` reads, whose object is another one
without them. Measured on all units; a table without rows says that no file needs them."""


def needed(table: Path = NEEDED) -> set[str] | None:
    """The files that get what `rows` finds for them; all of them as long as nobody has measured."""
    return {row["file"] for row in tsv.read(table)} if table.is_file() else None


def read_by(unit: str) -> set[str]:
    """The files of the tree that a unit reads, whatever `#if` says."""
    found, waiting = set(), [sources()[unit].path]
    while waiting:
        file = waiting.pop()
        found.add(str(file.relative_to(ROOT)))
        for name in INCLUDE.findall(file.read_text("latin-1")):
            header = next((path for folder in (file.parent, *includes()) if (path := folder / name).is_file()), None)
            if header and header.is_relative_to(ROOT) and str(header.relative_to(ROOT)) not in found:
                waiting.append(header)
    return found


def measured(differ: list[str], files: set[str]) -> None:
    """Write the table: `differ` are the units whose objects are other ones without the lines, `files` those that have a row."""
    tsv.write(NEEDED, ["file", "unit"], sorted((file, unit) for unit in differ for file in read_by(unit) & files), NEEDED_HEAD)


def code_lines(text: str) -> list[tuple[int, int, str]]:
    """(line of the file, its number for the compiler, the code) of each line with code."""
    blank, last = [], 0
    for comment in comments.comments(text):
        blank += [text[last:comment.start], re.sub(r"[^\n]", " ", text[comment.start:comment.end])]
        last = comment.end
    found, number = [], 1
    for at, line in enumerate("".join([*blank, text[last:]]).split("\n"), 1):
        if code := CLAIM.sub("", line, count=1).strip() if CLAIM.match(line) else line.strip():
            found.append((at, number, code))
        number = int(match[1]) if (match := LINE.match(line)) else number + 1
    return found


def rows(name: str, ours: str, clean: str) -> list[tuple[int, str]]:
    """(line of the clean file, what goes in front of it: `va.h` or a number of empty lines). It also proves that no code was changed."""
    before, after = code_lines(ours), code_lines(clean)
    behind_va = {index - count for count, index in enumerate(index for index, (_, _, code) in enumerate(before) if VA_H.fullmatch(code))}
    before = [line for line in before if not VA_H.fullmatch(line[2])]
    if [code for _, _, code in before] != [code for _, _, code in after]:
        place = next((line for (line, _, code), other in zip(before, after) if code != other[2]), "end")
        raise SystemExit(f"[clean] {name}:{place}: the clean file has other code")
    found, added = [], 0
    for index, ((_, want, _), (line, have, code)) in enumerate(zip(before, after)):
        if index and LINE.match(after[index - 1][2]):
            added = 0
        if index in behind_va:
            found.append((line, "va.h"))
            added += 1
        if want >= LONG > have + added:
            if index and after[index - 1][2].endswith("\\"):
                raise SystemExit(f"[clean] {name}: no empty line can stand in front of line {line}, which continues another")
            found.append((line, str(want - have - added)))
            added = want - have
        if (want >= LONG) != (have + added >= LONG):
            raise SystemExit(f"[clean] {name}:{line}: has number {have + added}, and {want} with us")
    return found
