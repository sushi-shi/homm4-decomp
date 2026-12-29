"""homm4.match.link_state - how much of the linked program is the original, section by section.

    build/link/heroes4.exe + the original as LINK wrote it  --homm4 link-diff --write-->  config/link_state.tsv  -->  README.md

    offset  0         |headers| .text ............ | .rdata ... | .data .. | .rsrc |
    there             |  ==== | ====XXXXXXXXXXXXXX | ===XXXXXXX | ==XX==== | ===== |
                                    ^ one wrong length moves everything behind it
"""
from __future__ import annotations

import datetime
from pathlib import Path
from typing import NamedTuple

from homm4.core import image, resources, tsv
from homm4.core.pe import Pe
from homm4.core.project import ROOT

SOURCE = "source.txt"                                    # beside an image: the commit that its objects were compiled from
STATE = ROOT / image.path("config/link_state.tsv")
EXACT = ROOT / image.path("config/exact/link_state.tsv")           # the same of `homm4 link --exact`, as long as there is one
HEADER = ["part", "same", "bytes", "size", "our_size", "memory", "our_memory", "beside", "unknown"]
BANNER = """Written by `{command}`; do not edit. The linked program against the original, at the same file offsets.
linked: {linked}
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
    linked: str             # the day, and the commit of the source: "2026-12-26 from 3a98a82b5"
    parts: list[Part]       # the headers, the sections, the whole file


def original(there: Pe, here: Pe) -> bytes:
    """The original's file as LINK wrote it, with the resources, too, once ours are the same."""
    if not image.IS_GAME:
        return there.data
    data, section = bytearray(there.data), there.section(".rsrc")
    if (linked := resources.as_linked(there, here)) is not None:
        data[section.raw:section.raw + section.raw_size] = linked.ljust(section.raw_size, b"\0")
    return bytes(data)


def measure(there: Pe, here: Pe, beside: dict[str, tuple[int, int]]) -> State:
    """`beside`: section -> its bytes that are equal, and those that are unknown, when the two lie beside each other by name."""
    linked = original(there, here)

    def part(name: str, start: int, size: int, our_size: int, memory: int = 0, our_memory: int = 0) -> Part:
        a, b = linked[start:start + size], here.data[start:start + size]
        same = sum(x == y for x, y in zip(a, b))
        return Part(name, same, len(a), size, our_size, memory, our_memory, *beside.get(name, (0, 0)))

    first, ours = min(s.raw for s in there.sections if s.raw_size), {s.name: s for s in here.sections}
    parts = [part("headers", 0, first, min(s.raw for s in here.sections if s.raw_size))]
    for section in there.sections:
        mine = ours.get(section.name)
        parts.append(part(section.name, section.raw, section.raw_size, mine.raw_size if mine else 0, section.size, mine.size if mine else 0))
    parts.append(part("whole file", 0, len(there.data), len(here.data)))
    day, source = datetime.date.fromtimestamp(here.path.stat().st_mtime).isoformat(), here.path.with_name(SOURCE)
    return State(f"{day} from {source.read_text().strip()}" if source.is_file() else day, parts)


def write(state: State, path: Path = STATE) -> bool:
    command = ("homm4" if image.IS_GAME else f"homm4 --image {image.KEY}") + " link-diff --write"
    if path == EXACT:
        command += " --image " + image.path("build/link/exact")
    return tsv.write(path, HEADER, state.parts, BANNER.format(linked=state.linked, command=command))


def read(path: Path = STATE) -> State | None:
    if not path.is_file():
        return None
    linked = next(line.split(": ")[1] for line in path.read_text().splitlines() if line.startswith("# linked: "))
    return State(linked, [Part(row["part"], *(int(row[key]) for key in HEADER[1:])) for row in tsv.read(path)])
