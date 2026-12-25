"""homm4.match.link_state - how much of the linked program is the original, section by section.

    build/link/heroes4.exe + the original as LINK wrote it  --homm4 link-diff --write-->  config/link_state.tsv  -->  README.md

    offset  0         |headers| .text ............ | .rdata ... | .data .. | .rsrc |
    there             |  ==== | ====XXXXXXXXXXXXXX | ===XXXXXXX | ==XX==== | ===== |
                                    ^ one wrong length moves everything behind it
"""
from __future__ import annotations

import datetime
from typing import NamedTuple

from homm4.core import tsv
from homm4.core.pe import Pe
from homm4.core.project import ROOT

STATE = ROOT / "config/link_state.tsv"
HEADER = ["part", "same", "bytes", "size", "our_size", "memory", "our_memory", "beside", "unknown"]
BANNER = """Written by `homm4 link-diff --write`; do not edit. The linked program against the original, at the same file offsets.
linked: {date}
same    equal bytes, of `bytes`
size    of the part in the file; memory: when loaded, 0 for what is no section. The size in memory of .data includes .bss.
beside  equal bytes when each function and variable lies beside the one of its name; unknown: they refer to something without a name.
        0 for what holds neither."""


class Part(NamedTuple):
    name: str
    same: int
    bytes: int
    size: int
    our_size: int
    memory: int
    our_memory: int
    beside: int = 0
    unknown: int = 0


class State(NamedTuple):
    date: str
    parts: list[Part]       # the headers, the sections, the whole file


def measure(there: Pe, here: Pe, beside: dict[str, tuple[int, int]]) -> State:
    """`beside`: section -> its bytes that are equal, and those that are unknown, when the two lie beside each other by name."""
    def part(name: str, start: int, size: int, our_size: int, memory: int = 0, our_memory: int = 0) -> Part:
        a, b = there.data[start:start + size], here.data[start:start + size]
        return Part(name, sum(x == y for x, y in zip(a, b)), len(a), size, our_size, memory, our_memory, *beside.get(name, (0, 0)))

    first, ours = min(s.raw for s in there.sections if s.raw_size), {s.name: s for s in here.sections}
    parts = [part("headers", 0, first, min(s.raw for s in here.sections if s.raw_size))]
    for section in there.sections:
        mine = ours.get(section.name)
        parts.append(part(section.name, section.raw, section.raw_size, mine.raw_size if mine else 0, section.size, mine.size if mine else 0))
    parts.append(part("whole file", 0, len(there.data), len(here.data)))
    return State(datetime.date.fromtimestamp(here.path.stat().st_mtime).isoformat(), parts)


def write(state: State) -> bool:
    return tsv.write(STATE, HEADER, state.parts, BANNER.format(date=state.date))


def read() -> State | None:
    if not STATE.is_file():
        return None
    date = next(line.split(": ")[1] for line in STATE.read_text().splitlines() if line.startswith("# linked: "))
    return State(date, [Part(row["part"], *(int(row[key]) for key in HEADER[1:])) for row in tsv.read(STATE)])
