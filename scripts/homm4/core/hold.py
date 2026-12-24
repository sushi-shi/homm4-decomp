"""homm4.core.hold - what is switched off for now, and why.

Decided by the user on 2026-12-24: first match as many functions as possible. The checks run once, when a lot of functions
are in; then come the last points up to 100%, the link order and the data sections. A command that is only discouraged gets
run by habit, so these refuse to start:

    homm4 build            without --fast, or --fast with more units than MANY
    homm4 status           update, check (both need a whole build)
    homm4 parity
    homm4 vc6 check
    homm4 sema shape       without a target
    the unit tests (three files)

HOMM4_ALLOW_CHECKS=1 lets them run. Set it only when the user has asked for the checks. To end the hold, delete this file and
its callers.
"""
from __future__ import annotations

import os

ALLOW = "HOMM4_ALLOW_CHECKS"
MANY = 12


def refuse(what: str, instead: str) -> None:
    """End the program, unless the user has asked for the checks."""
    if os.environ.get(ALLOW) != "1":
        raise SystemExit(f"[homm4] refused: {what} is switched off for now.\n"
                         "  Why: since 2026-12-24 we only match, as many functions as possible. The checks take minutes of a\n"
                         "       shared machine, and all of them run once when a lot of functions are in.\n"
                         f"  Instead: {instead}\n"
                         "  The user decided this and ends it. Do not work around it; scripts/homm4/core/hold.py has the list.")
