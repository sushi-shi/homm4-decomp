"""homm4.match.ledger - config/match_baseline.tsv: the banked scores, one row for each address.

    cur   what the tree compiled when `homm4 status update` last ran
    max   the best score of this source text of the function
    hist  the best score of any text of it
"""
from __future__ import annotations

import subprocess
from dataclasses import dataclass
from pathlib import Path

from homm4.core import tsv
from homm4.core.project import ROOT

LEDGER = ROOT / "config/match_baseline.tsv"
HEADER = ["unit", "fn", "cur_fuzzy", "max_fuzzy", "hist_fuzzy", "rva", "src_hash"]
BANNER = """\
Written by `homm4 status update`; do not edit.
Invariant: cur_fuzzy <= max_fuzzy <= hist_fuzzy. The address is the key.
cur_fuzzy   the last banked build; `-` when it held no such function
max_fuzzy   the best score of the function's present source text (src_hash)
hist_fuzzy  the best score of any source text
src_hash    of the definition's tokens, without comments and layout; `-` when
            the function has no definition in our sources"""


@dataclass(frozen=True)
class Row:
    unit: str
    name: str
    cur: float | None
    max: float
    hist: float
    src_hash: str           # `-`: no definition of its own

    def __post_init__(self) -> None:
        if not (self.cur or 0.0) <= self.max <= self.hist:
            raise ValueError(f"{self.unit} {self.name}: CUR {self.cur}, MAX {self.max}, HIST {self.hist}")


def update_rows(current: dict[int, tuple[str, str, float, str]], previous: dict[int, Row]) -> dict[int, Row]:
    """The ledger after a build. `current`: address -> unit, name, score, source hash.

    MAX starts again only when the function's own text changed. A score that
    moved while the text stayed moves CUR alone, and HIST never falls.
    """
    rows = {}
    for rva, (unit, name, score, text) in current.items():
        old, score = previous.get(rva), round(score, 4)
        if old is None:
            rows[rva] = Row(unit, name, score, score, score, text)
            continue
        edited = "-" not in (text, old.src_hash) and text != old.src_hash
        rows[rva] = Row(unit, name, score, score if edited else max(old.max, score), max(old.hist, score),
                        old.src_hash if text == "-" else text)
    for rva, old in previous.items():
        if rva not in rows:
            rows[rva] = Row(old.unit, old.name, None, old.max, old.hist, old.src_hash)
    return dict(sorted(rows.items()))


def parse(text: str, where: str) -> dict[int, Row]:
    return {int(row["rva"], 16): Row(row["unit"], row["fn"], None if row["cur_fuzzy"] == "-" else float(row["cur_fuzzy"]),
                                     float(row["max_fuzzy"]), float(row["hist_fuzzy"]), row["src_hash"])
            for row in tsv.parse(text, where)}


def read(path: Path = LEDGER) -> dict[int, Row]:
    return parse(path.read_text(), str(path))


def at(revision: str) -> dict[int, Row]:
    """The ledger of a commit."""
    done = subprocess.run(["git", "show", f"{revision}:{LEDGER.relative_to(ROOT)}"], cwd=ROOT, capture_output=True, text=True)
    if done.returncode:
        raise SystemExit(f"[status] {done.stderr.strip()}")
    return parse(done.stdout, revision)


def write(rows: dict[int, Row]) -> bool:
    return tsv.write(LEDGER, HEADER, (
        (row.unit, row.name, "-" if row.cur is None else f"{row.cur:.4f}", f"{row.max:.4f}", f"{row.hist:.4f}",
         f"{rva:#x}", row.src_hash) for rva, row in rows.items()), BANNER)
