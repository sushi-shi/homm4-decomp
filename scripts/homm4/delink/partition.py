"""homm4.delink.partition - every byte of .text has one place.

    | function | 90 90 | function | switch table | 90 | ... | funclet | stub | cc cc | ...

A byte that no function, switch table or exception piece covers has to be
padding: 0x90 or 0xCC. Anything else is open: a function nobody found, or an
end in the wrong place. Two pieces on one byte stop the stage.
"""
from __future__ import annotations

from collections import Counter

from homm4.core import tables
from homm4.core.pe import Pe
from homm4.delink.eh_band import Piece

PADDING = b"\x90\xcc"


def check(image: Pe, band: list[Piece]) -> int:
    """Print the partition; the number of open bytes."""
    parts = [(f.rva, f.code, "code") for f in tables.functions()]
    parts += [(f.rva + f.code, f.size - f.code, "switch tables") for f in tables.functions() if f.size > f.code]
    parts += [(p.rva, p.size, "exception stubs" if p.state < 0 else "exception funclets") for p in band]
    count, holes, at = Counter(), [], image.text.rva
    for rva, size, kind in [*sorted(parts), (image.text.end, 0, "code")]:
        if rva < at:
            raise SystemExit(f"[delink] {rva:#x} ({kind}) lies inside the piece in front of it")
        gap = image.read(at, rva - at) if rva > at else b""
        if gap.strip(PADDING):
            holes.append((at, gap))
            count["open"] += len(gap)
        else:
            count["padding"] += len(gap)
        count[kind] += size
        at = rva + size
    print("[delink] .text: " + ", ".join(f"{size:,} {kind}" for kind, size in count.most_common())
          + f"; {sum(count.values()):,} of {image.text.size:,} bytes")
    for rva, gap in holes:
        print(f"[delink] OPEN {rva:#x}, {len(gap)} bytes: {gap[:16].hex(' ')}")
    return count["open"]
