"""homm4.core.hold - what is switched off for now, and why.

The project's owner decided the order of the work: match as many functions as possible, and next to it the link, the search for lost
helpers and the cleanup. The checks run once, when a lot of functions are in. A command that is only discouraged gets run by habit, so these
refuse to start:

    homm4 build            without --fast, or --fast with more units than MANY
    homm4 status check     (`status update` runs: README.md shows its numbers. Who merges the branches runs it, nobody else)
    homm4 parity
    homm4 vc6 check
    the unit tests (three files)

HOMM4_ALLOW_CHECKS=1 lets them run. Set it only when the project's owner has asked for the checks. To end the hold, delete this file and
its callers.
"""
from __future__ import annotations

import os

ALLOW = "HOMM4_ALLOW_CHECKS"
MANY = 12


def refuse(what: str, instead: str) -> None:
    """End the program, unless the project's owner has asked for the checks."""
    if os.environ.get(ALLOW) != "1":
        raise SystemExit(f"[homm4] refused: {what} is switched off for now.\n"
                         "  Why: the checks wait. They take minutes of a shared machine, and all\n"
                         "       of them run once, when a lot of functions are in.\n"
                         f"  Instead: {instead}\n"
                         "  The project's owner decided this and ends it. Do not work around it; scripts/homm4/core/hold.py has the list.")
