"""homm4.match.open_functions - the rows of docs/todos/open-functions.md.

    config/match_baseline.tsv --> function, unit --+
    the page itself ------------> the last two ----+--> the page

    A function below MAX 100% has a row. The columns "Decision" and "What is left" are written by hand and stay as they are.
"""
from __future__ import annotations

import re
import subprocess

from homm4.core import tsv
from homm4.core.project import ROOT, SPEC
from homm4.match.ledger import Row
from homm4.match.readme import exact

PAGE = ROOT / "docs/todos/open-functions.md"
ROW = re.compile(r"^\| `(0x[0-9a-f]{8})` `[^`]*` \| `\w+` \| (.*) \|\n", re.M)
NEW = "| not examined"


def titles(names: list[str]) -> list[str]:
    """`class::name` of decorated names, without the unnamed namespace of a file."""
    done = subprocess.run(["llvm-undname", "--no-access-specifier", "--no-calling-convention", "--no-member-type", "--no-return-type",
                           "--no-variable-type"], input="".join(name + "\n" for name in names), capture_output=True, text=True, check=True)
    texts = [block.strip("\n").split("\n")[-1] for block in done.stdout.split("\n\n") if block.strip()]
    return [re.sub(r"^.*\.cpp\d*'?::|`anonymous[^']*'::", "", text.split("(")[0]) for text in texts]


def write(rows: dict[int, Row]) -> bool:
    text, base = PAGE.read_text(), SPEC["inputs"]["retail"]["image_base"]
    notes = {int(match[1], 16) - base: match[2] for match in ROW.finditer(text)}
    left = sorted(rva for rva, row in rows.items() if not exact(row.max))
    names = titles([rows[rva].name for rva in left]) if left else []
    table = "".join(f"| `{rva + base:#010x}` `{name}` | `{rows[rva].unit}` | {notes.get(rva, NEW)} |\n" for rva, name in zip(left, names, strict=True))
    head, rule, tail = text.partition("| --- | --- | --- | --- |\n")
    return tsv.write_if_changed(PAGE, (head + rule + table + ROW.sub("", tail)).encode())
