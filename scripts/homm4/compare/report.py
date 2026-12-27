"""homm4.compare.report - score one unit with objdiff.

    build/objdiff/normalized/{base,target}/<unit>.obj  --objdiff-cli-->  build/objdiff/report/<unit>.json
"""
from __future__ import annotations

import argparse
import json
import subprocess
import tempfile
from pathlib import Path

from homm4.compare.normalize import NORMALIZED
from homm4.core import image, tsv
from homm4.core.project import ROOT

REPORT = ROOT / image.path("build/objdiff/report")
#: "all": the names and the addends of both sides have to be equal.
OPTIONS = {"functionRelocDiffs": "all"}


def entry(unit: str) -> dict:
    """The unit in an objdiff project."""
    return {"name": unit, "base_path": str(NORMALIZED / "base" / f"{unit}.obj"),
            "target_path": str(NORMALIZED / "target" / f"{unit}.obj")}


def score(entries: list[dict]) -> dict:
    """objdiff's report of the objects."""
    with tempfile.TemporaryDirectory() as folder:
        (Path(folder) / "objdiff.json").write_text(json.dumps(
            {"build_base": False, "build_target": False, "options": OPTIONS, "units": entries}))
        done = subprocess.run(["objdiff-cli", "report", "generate", "-p", folder, "-o", f"{folder}/report.json"],
                              capture_output=True, text=True)
        if done.returncode:
            raise SystemExit("[report] objdiff-cli failed:\n" + done.stdout + done.stderr)
        return json.loads((Path(folder) / "report.json").read_text())


def functions(unit: str) -> dict[str, float]:
    """Name of each function of the unit in the executable -> how equal ours is, in percent."""
    report = json.loads((REPORT / f"{unit}.json").read_text())
    return {function["name"]: float(function.get("fuzzy_match_percent", 0.0))
            for part in report["units"] for function in part.get("functions", [])}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 report", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit")
    unit = parser.parse_args(argv).unit
    tsv.write_if_changed(REPORT / f"{unit}.json", (json.dumps(score([entry(unit)]), indent=1) + "\n").encode())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
