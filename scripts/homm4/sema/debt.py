"""homm4.sema.debt - `homm4 debt` (homm4.cleanliness.debt) with the kind that is read from the debug objects."""
from __future__ import annotations

from pathlib import Path

from homm4.build import debug_link
from homm4.cleanliness import debt
from homm4.core import image
from homm4.sema import first


def changed(file: str) -> bool:
    """Whether the source is newer than its debug object."""
    nearest = debug_link.nearest(Path(file).stem)
    return nearest is not None and file in nearest[1]


def main(argv: list[str] | None = None) -> int:
    if image.IS_GAME:
        debt.LATER["call 2002 lacks"] = first.all_sisters
        debt.UNASKED["call 2002 lacks"] = changed
    return debt.main(argv)
