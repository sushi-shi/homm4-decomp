"""homm4.clean.exact_lines - what the exact build puts back into its copies of the files.

A clean file gives the same code, but Visual C++ 6.0 can write some functions of it in another order. Two things decide that:

- The compiler writes the number of a statement's line into its intermediate code, in one byte up to 127 and in three from 128 on. With
  a precompiled header the place in that code decides which function comes first. A clean file is shorter, so statements that stand behind
  line 127 with us can stand in front of it there. It seldom shows: of 167 units only compressed_filter needs the empty lines.
- va.h: a header more and the names of its two macros take memory in the compiler, and it takes some types in the order of their
  addresses. An empty va.h is not enough.

    ours            clean               exact build
    | #include va   |                   | #include "va.h"
    |               +-- line 90: a();   |
    +-- 127 --      |                   +-- 127 --        37 empty lines in front of line 90
    | 128: a();     +-- 127 --          | 128: a();
"""
from __future__ import annotations

import re

from homm4.clean import comments

#: The first number that takes three bytes.
LONG = 128
LINE = re.compile(r"[ \t]*#[ \t]*line[ \t]+(\d+)")
#: The header of the claims, `VA(address, size)` and `DATA(address)`. Only the exact build has a copy, cmake/va.h.
VA_H = re.compile(r'[ \t]*#[ \t]*include[ \t]*"va\.h"[ \t]*')
CLAIM = re.compile(r"([ \t]*)(?:VA|DATA)\([^()\n]*\)[ \t]*")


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
