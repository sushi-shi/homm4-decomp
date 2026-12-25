"""homm4.sema.debt - `homm4 debt` (homm4.cleanliness.debt) with the kind that is read from the debug objects."""
from __future__ import annotations

from homm4.cleanliness import debt
from homm4.sema import first


def main(argv: list[str] | None = None) -> int:
    debt.LATER["call 2002 lacks"] = first.all_sisters
    return debt.main(argv)
