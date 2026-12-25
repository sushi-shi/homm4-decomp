"""homm4.core.line_numbers - the numbers that the compiler gives to the lines of a file.

    line of the file    1    2    3    4        5    6
                                      #line 40
    its number          1    2    3    4        40   41

`#line` stands above a use of __LINE__ whose number the original has kept. Everything that the compiler writes about lines (the /Zd
records, the messages) counts like that. The numbers may go back, so one number can belong to several lines.
"""
from __future__ import annotations

import re
from functools import cache
from pathlib import Path

DIRECTIVE = re.compile(r"\s*#\s*line\s+(\d+)")


@cache
def numbers(path: Path) -> list[int] | None:
    """The number of each line; None for a file without `#line`, whose lines have their own."""
    text = path.read_text("latin-1")
    if "#" not in text or not any(DIRECTIVE.match(line) for line in text.splitlines()):
        return None
    found, number = [], 1
    for line in text.splitlines():
        found.append(number)
        number = int(match[1]) if (match := DIRECTIVE.match(line)) else number + 1
    return found


def lines(path: Path, number: int) -> list[int]:
    """The lines of the file with this number."""
    own = numbers(path)
    return [number] if own is None else [line for line, one in enumerate(own, 1) if one == number]


def number(path: Path, line: int) -> int:
    own = numbers(path)
    return line if own is None else own[line - 1]
