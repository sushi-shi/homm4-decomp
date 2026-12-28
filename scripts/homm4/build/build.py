"""homm4.build.build - compile, compare and print scores. Writes only build/ unless asked to write placements.

  homm4 build --fast U [U...]   the named units: MAX movements against the ledger, and
                                what keeps their functions from being compared, and marks of the type information that
                                differ from the original's: marks.py
  homm4 --image editor build    every unit of config/units.editor.toml, with the editor's placements and scores
  homm4 build                   the game, then the other pinned images in order
  homm4 build --skip-image editor   just the game

`homm4 configure --help` shows the stages.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys

from homm4.build import configure, marks
from homm4.cleanliness import debt
from homm4.compare import normalize
from homm4.compile import claim_comments, placements
from homm4.core import image, tables, tsv
from homm4.core.project import ROOT
from homm4.delink import targets
from homm4.init import toolchain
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
    objects say which these are. They are cut again when a unit got a new name."""
    objects = [targets.RAW / f"{unit}.obj" for unit in units if tables.has_code(unit)]
    if not all(path.is_file() for path in (targets.FUNCLETS, *objects)):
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


def all_images(skip: list[str], write_placements: bool) -> int:
    """Choose the image before importing its tables, including the game in its own process."""
    selected = {key: pin for key, pin in image.pins().items() if key not in skip}
    for key, pin in selected.items():
        if not (ROOT / pin["path"]).is_file() and not os.environ.get(pin["env"]):
            message = f"[build] missing {pin['name']}. Run `homm4 --image {key} init --exe FILE`"
            if key != image.GAME:
                message += f" or use `homm4 build --skip-image {key}`"
            raise SystemExit(message)
        toolchain.stage(pin, None, required=True)
    for key in selected:
        print(f"[build] image {key}", flush=True)
        command = [sys.executable, "-m", "homm4", "--image", key, "build"]
        if write_placements and key != image.GAME:
            command.append("--write-placements")
        if result := subprocess.run(command, cwd=ROOT).returncode:
            print(f"[build] failed: {key}", file=sys.stderr)
            return result
    print(f"[build] built {', '.join(selected)}" + (f", skipped {', '.join(skip)}" if skip else ""))
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 build", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fast", nargs="+", metavar="U", help="only these units")
    parser.add_argument("--skip-image", action="append", default=[], metavar="KEY",
                        choices=[key for key in image.pins() if key != image.GAME], help="omit an editor from the full build")
    parser.add_argument("--write-placements", action="store_true", help="refresh each editor's placements before comparison")
    args = parser.parse_args(argv)
    units = args.fast
    if units is not None and (args.skip_image or args.write_placements):
        parser.error("--skip-image and --write-placements apply only to full builds")
    if units is None and not os.environ.get(image.ENV):
        return all_images(args.skip_image, args.write_placements)
    if args.skip_image:
        parser.error("--skip-image cannot be combined with a selected image")
    if args.write_placements and image.IS_GAME:
        parser.error("the game has no placements table")
    if claim_comments.main([]):
        raise SystemExit("[build] `homm4 claim-comments --fix` moves the comments up")
    if units is None:
        graph = configure.configure()
        if not image.IS_GAME:
            # The editor's own claims locate code shared with the game. Compare against
            # the resulting table only after it has been checked or refreshed.
            ninja(graph, ["placements-inputs"])
            placements.main(["--write" if args.write_placements else "--check"])
            if args.write_placements:
                graph = configure.configure()     # a new table becomes an input
        ninja(graph, ["all"])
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
