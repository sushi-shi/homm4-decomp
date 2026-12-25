"""homm4.compile.comment_width - comments in at most 100 columns, a tab counting as four.

Only a paragraph with a wider line is wrapped again; the others keep their lines. A paragraph ends at an empty comment line, at another
indentation and at a list item. These lines stay as they are: drawings, tables, and what is indented behind the slashes.
"""
from __future__ import annotations

import re
import textwrap

LIMIT = 100
COMMENT = re.compile(r"(\s*)//(.*)$")
#: Indented, in columns, or drawn. A line of words has none of it.
DRAWN = re.compile(r"\s{2,}|\t|\s?[|+/\\]|.*[^\s.!?:\"] {3,}\S|\s?[-=*]{3,}")
ITEM = re.compile(r"\s?(?:[-*]|\d+\.) \S")
#: What stands between backquotes or in the brackets of a heading stays on one line, if it is short.
TOGETHER = re.compile(r"`[^`]{1,40}`|^(?:Dead in retail|Added) \([^)]{1,40}\):")
GLUE = "\x00"


def width(line: str) -> int:
    return len(line.expandtabs(4))


def wrap(words: str, room: int, hanging: str) -> list[str]:
    words = TOGETHER.sub(lambda found: found[0].replace(" ", GLUE), words)

    def lines(columns: int) -> list[str]:
        return textwrap.wrap(words, columns, subsequent_indent=hanging, break_long_words=False, break_on_hyphens=False)
    best = lines(room)
    for columns in range(room - 1, room * 4 // 5, -1):      # rather a narrower paragraph than a last line of one word
        if len(best[-1]) >= 24 or len(other := lines(columns)) > len(best):
            break
        best = other
    return [line.replace(GLUE, " ") for line in best]


def paragraphs(lines: list[str]) -> list[tuple[int, int]]:
    """Start and end of every run of comment lines that holds sentences."""
    found, start, before = [], None, None
    for at, line in enumerate([*lines, ""]):
        match = COMMENT.match(line)
        words = match and match[2].strip() and not DRAWN.match(match[2])
        if start is not None and (not words or ITEM.match(match[2]) or match[1] != before):
            found.append((start, at))
            start = None
        if words and start is None:
            start, before = at, match[1]
    return found


def wrapped(text: str) -> tuple[str, int]:
    """The text with its wide comments wrapped, and how many lines were too wide."""
    lines, out, last, count = text.split("\n"), [], 0, 0
    for start, end in paragraphs(lines):
        wide = sum(width(line) > LIMIT for line in lines[start:end])
        if not wide:
            continue
        indent = COMMENT.match(lines[start])[1]
        words = " ".join(COMMENT.match(line)[2].strip() for line in lines[start:end])
        hanging = "  " if ITEM.match(words) else ""
        new = [f"{indent}// {line}" for line in wrap(words, LIMIT - width(indent) - 3, hanging)]
        out += lines[last:start] + new
        last, count = end, count + wide
    return "\n".join([*out, *lines[last:]]), count
