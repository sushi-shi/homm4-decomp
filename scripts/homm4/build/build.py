"""homm4.build.build - compile, compare and print scores. Writes only build/.

  homm4 build --fast U [U...]   the named units: MAX movements against the ledger, and
                                what keeps their functions from being compared, and marks of the type information that
                                differ from the original's: marks.py
  homm4 build                   every unit of config/units.toml, then the table of scores

`homm4 configure --help` shows the stages.
"""
from __future__ import annotations

import argparse
import re
import subprocess

from homm4.build import configure, marks
from homm4.cleanliness import debt
from homm4.compare import normalize
from homm4.compile import claim_comments
from homm4.core import hold, image, tables, tsv
from homm4.core.project import ROOT
from homm4.delink import targets
from homm4.match import status

#: The machine is shared, and more Wine processes than this do not finish sooner.
JOBS = "6"


def ninja(graph, targets: list[str], units: list[str] | None = None) -> None:
    done = subprocess.run(["ninja", "-j", JOBS, "-f", str(graph.relative_to(ROOT)), *targets],
                          cwd=ROOT, capture_output=True, text=True)
    lines = [line for line in done.stdout.splitlines() if not re.match(r"\[\d+/\d+\]|ninja: no work", line)]
    if done.returncode:
        raise SystemExit("\n".join(["[build] FAILED", *lines]) + done.stderr)
    for line in lines:                          # a stage's own report is `[stage] ...`; its log needs no reader here
        other = units and "FINDING" in line and not any(f"/{unit}." in line for unit in units)
        if not other and (not line.startswith("[") or "FINDING" in line):
            print(line)


def make(units: list[str]) -> None:
    """Compile and compare these units. In a new checkout the names that they refer to come from units not compiled yet; the original's
    objects say which these are."""
    if not targets.FUNCLETS.is_file():
        ninja(configure.configure([]), [str(targets.FUNCLETS.relative_to(ROOT))])
    if new := configure.neighbours(units):
        print(f"[build] {len(new)} more units are compiled this once, for the names that {' '.join(units)} refers to")
    ninja(configure.configure([*units, *new]), units, units)


def findings(unit: str) -> None:
    """What normalisation could not settle."""
    every = tsv.read(normalize.FINDINGS / f"{unit}.tsv")
    rows = [row for row in every if row["kind"] != "extra"]
    for row in rows[:25]:
        print(f"[build]   {row['kind']}: {row['function'] + ': ' if row['function'] != '-' else ''}{row['text']}")
    if len(rows) > 25:
        print(f"[build]   ... {len(rows) - 25} more in {(normalize.FINDINGS / unit).relative_to(ROOT)}.tsv")
    if extra := len(every) - len(rows):
        print(f"[build]   {extra} functions of our object stand in other units or have no address: "
              f"`extra` in {(normalize.FINDINGS / unit).relative_to(ROOT)}.tsv")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 build", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fast", nargs="+", metavar="U", help="only these units")
    units = parser.parse_args(argv).fast
    if units is None or len(units) > hold.MANY:
        hold.refuse("a build of all units" if units is None else f"a build of {len(units)} units at once",
                    "build the unit you work on, `homm4 build --fast UNIT`, and commit it.")
    if claim_comments.main([]):
        raise SystemExit("[build] `homm4 claim-comments --fix` moves the comments up")
    if units is None:
        ninja(configure.configure(), ["all"])
        return status.summary()
    make(units)
    units = [unit for unit in units if tables.has_code(unit)]
    status.movements(units)
    for unit in units:
        findings(unit)
        for line in marks.wrong(unit) if image.IS_GAME else ():     # that table is the game's
            print(f"[build]   {line}")
    for line in debt.devices(units):
        print(f"[build] {line}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
