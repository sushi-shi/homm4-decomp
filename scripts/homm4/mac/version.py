"""homm4.mac.version - has a function of Complete the same code in the US program of 2.2?

    gen/link_view.exe (3.0)  orig/us-2.2/heroes4.exe -- once --> mac/us-2.2.tsv

The Mac program is 2.2.2. Where Complete still has the code of 2.2, a difference to the Mac does not come from the version."""
from __future__ import annotations

import hashlib
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path

from homm4.census import second_program
from homm4.core import tsv
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC

ROW = SPEC["inputs"]["us-2_2"]
PATH = ROOT / ROW["path"]
TABLE = ROOT / "build/mac/us-2.2.tsv"


@cache
def likeness() -> dict[int, float]:
    """RVA in Complete -> 1.0 for the same code, else the share of equal instructions. Empty without the program."""
    if not PATH.is_file():
        print(f"[mac] without {ROW['path']} nothing tells the version: `homm4 init {ROW['option']} FILE` stages it", flush=True)
        return {}
    made = " ".join(hashlib.sha256(path.read_bytes()).hexdigest()[:16] for path in (PATH, VIEW, Path(second_program.__file__)))
    if not TABLE.is_file() or TABLE.open().readline().split() != ["#", *made.split()]:
        print("[mac] pairing Complete with the US program of 2.2: once, about four minutes", flush=True)
        with ProcessPoolExecutor(2) as pool:
            ours, theirs = pool.map(second_program.read, (VIEW, PATH))
        places = second_program.refine(ours, theirs, second_program.in_order(ours.functions, theirs.functions), {})
        there = {function.rva: function for function in theirs.functions}
        tsv.write(TABLE, ["rva", "there", "alike"],
                  ((f"{function.rva:#x}", f"{pair.rva:#x}", f"{second_program.likeness(function, pair):.3f}")
                   for function in ours.functions if (pair := there.get(places.get(function.rva)))),
                  f"{made}\nEvery function of Complete with its pair in the US program of 2.2, and how much of the code is the same.")
    return {int(row["rva"], 16): float(row["alike"]) for row in tsv.read(TABLE)}
