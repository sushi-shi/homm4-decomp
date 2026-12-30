"""homm4.compile.claim_comments - a definition's comment stands above its claims, in at most 100 columns.

    // Shortens a number: 1200 becomes 1.2k.        the comment
    VA(0x00401000, 0x446)                           the claims
    std::string abbreviate_number(...)              the definition

    #line 501                                       the line that the program names
    PROFILE_BLOCK("mark enemies");                  what names it: nothing stands between, or the number is another one

  homm4 claim-comments          list comments that stand between a claim and its definition, and what stands behind a #line and does
                                not name a line; rc 1. Counts the comment lines that are too wide; those stop no build
  homm4 claim-comments --fix    move the comments above the claims and above #line, and wrap the paragraphs of the wide ones
"""
from __future__ import annotations

import argparse
import re

from homm4.compile import comment_width
from homm4.compile.claims import MACROS
from homm4.core import image
from homm4.core.project import ROOT

CLAIM = re.compile(rf"\s*(?:{'|'.join(sorted(MACROS))})\([^)]*\)\s*$|#line \d+\s*$")
#: Behind `#line N`: one statement, which has the number of its line.
NUMBERED = re.compile(r"^#line \d+[ \t]*\n(?![^;]*\b(?:PROFILE_BLOCK|__LINE__)\b)", re.M)
COMMENT = re.compile(r"\s*//")


def reordered(lines: list[str]) -> tuple[list[str], list[int]]:
    """The lines with every misplaced comment moved up, and where those stood."""
    out, moved, at = [], [], 0
    while at < len(lines):
        if not CLAIM.match(lines[at]):
            out.append(lines[at])
            at += 1
            continue
        claims, comments = [], []
        while at < len(lines) and (CLAIM.match(lines[at]) or COMMENT.match(lines[at])):
            if COMMENT.match(lines[at]):
                comments.append(lines[at])
                moved.append(at + 1)
            else:
                claims.append(lines[at])
            at += 1
        out += comments + claims
    return out, moved


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 claim-comments", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fix", action="store_true")
    fix, count, wide = parser.parse_args(argv).fix, 0, 0
    apart = 0
    own = image.pin().get("sources", "game")
    for folder in ("src", "include"):
        for path in sorted((ROOT / folder / own).rglob("*")):
            if path.suffix not in (".cpp", ".h"):
                continue
            text = path.read_bytes().decode("latin-1")
            lines, moved = reordered(text.split("\n"))
            for match in NUMBERED.finditer("\n".join(lines)):
                print(f"{path.relative_to(ROOT)}: {match[0].strip()}: what stands behind it names no line")
                apart += 1
            text, wider = comment_width.wrapped("\n".join(lines))
            count, wide = count + len(moved), wide + wider
            for line in moved:
                print(f"{path.relative_to(ROOT)}:{line}: comment between a claim and its definition, or behind #line")
            if fix and (moved or wider):
                path.write_bytes(text.encode("latin-1"))
    if count or fix:
        print(f"[claim-comments] {count} misplaced" + (", moved up" if fix and count else ""))
    if wide:
        print(f"[claim-comments] {wide} comment lines wider than {comment_width.LIMIT} columns" + (", wrapped" if fix else ": --fix wraps them"))
    return 1 if apart or (count and not fix) else 0


if __name__ == "__main__":
    raise SystemExit(main())
