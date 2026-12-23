"""homm4.vc6.check - does everything that the tools of `homm4 vc6` rest on hold for these units?

    shim     the copied compiler makes the same object, and another one when an option is left out
    trace    the same with the hooks in the inline pass
    replay   the same from the saved streams, without those of the first pass
    cost     the counted tuples of each function are the cost in its record, and what the second pass read
"""
from __future__ import annotations

import argparse
from collections import Counter

from homm4.core.project import sources
from homm4.vc6 import il, shim


def undecorated(name: str) -> str:
    """The name in the stream: the second pass puts `_` or `@` in front of C names."""
    return name if name.startswith("?") else name[1:]


def control(compiler: str, unit: str) -> None:
    """The comparison of objects must be able to fail."""
    out = shim.UNITS / unit / "control.obj"
    if shim.compile_with(unit, out) != shim.direct(unit):
        raise SystemExit(f"[vc6] {unit}: the shim of {compiler} alone changes the object")
    if shim.compile_with(unit, out, VC6_BREAK="1") == shim.direct(unit):
        raise SystemExit(f"[vc6] {unit}: the object is the same without -Gy: the comparison proves nothing")


def replay(unit: str) -> list[str]:
    data = shim.compile_with(unit, shim.UNITS / unit / "replay.obj", VC6_FEED="il")
    return [] if data == shim.direct(unit) else ["the replay makes another object"]


def costs(unit: str, found: il.Unit, count: Counter) -> list[str]:
    used = [body for body in found.bodies if body.name or body.stored is not None]
    count["functions"] += len(used)
    count["unused functions"] += len(found.bodies) - len(used)
    wrong = [f"{body.name}: {body.cost} tuples, the record says {body.stored}"
             for body in used if body.name is None or body.stored != body.cost]
    own = {body.name: body.cost for body in used if body.name}
    for line in (shim.UNITS / unit / "trace.txt").read_text("latin-1").splitlines():
        event, *values = line.split("\t")
        if event == "root":
            count["compiled functions"] += 1
            if own.get(undecorated(values[0])) != int(values[1]):
                wrong.append(f"{values[0]}: {own.get(undecorated(values[0]))} tuples, the second pass read {values[1]}")
    return wrong


def run(args: argparse.Namespace) -> int:
    units = args.unit or list(sources())
    count, failed = Counter(), 0
    for compiler in sorted({sources()[unit].compiler for unit in units}):
        control(compiler, next(unit for unit in units if sources()[unit].compiler == compiler))
    for unit in units:
        found = il.of(unit)
        wrong = replay(unit) + costs(unit, found, count)
        count["units"] += 1
        failed += bool(wrong)
        for text in wrong[:5]:
            print(f"[vc6] {unit}: {text}")
    if not count["functions"]:
        raise SystemExit("[vc6] no function was checked")
    print(f"[vc6] {count['units']} units, {failed or 'none'} with a difference: the traced compiler and the replay "
          f"make the same objects;\n[vc6]   {count['functions']:,} functions have the cost that was counted, "
          f"{count['compiled functions']:,} of them compiled ({count['unused functions']:,} more are unused and have "
          f"no record)")
    return int(bool(failed))
