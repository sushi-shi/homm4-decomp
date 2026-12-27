"""homm4.vc6.check - does everything that the tools of `homm4 vc6` rest on hold for these units?

    shim     the copied compiler makes the same object, and another one when an option is left out
    trace    the same with the hooks in the inline pass
    replay   the same from the saved streams, without those of the first pass
    inline   every decision of the inline pass, and every budget, is the one that homm4.vc6.trace works out
    flow     every equal end that is joined or left and every exit that is copied or left is the one that homm4.vc6.flow
             works out, and each function finds the state that the frame of the one before it left
    registers   every choice of a register and every place in the frame is the one that homm4.vc6.allocation
                works out; the operands of + * & | stand in the order of their ranks, and the hash of a variable is that
                of its number
    cost     the counted tuples of each function are the cost in its record, and what the second pass read

What was found about a unit stays in build/vc6/units/<unit>/check.json, under a key: that of its object, the shim,
places.tsv, and the sources of homm4.vc6 that this module uses. While the key is the same the unit is not checked
again, but its numbers and its differences are part of every run. `--fresh` checks every unit again.

Where our rules are known to be wrong stands in config/vc6/known-differences.tsv. The check fails only for others. `--write`
writes that list again from all units.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path
from types import ModuleType

from homm4.compile import cc
from homm4.core import tables, tsv
from homm4.core.project import ROOT, sources
from homm4.vc6 import allocation, flow, il, places, shim, trace

TOGETHER = 6            # units at a time
KNOWN = ROOT / "config/vc6/known-differences.tsv"
ABOUT = ("Where the rules of homm4.vc6 are wrong about the compiler; nothing here is a mistake in the game. Nearly all are places in the\n"
         "frame: the compiler gives none to a value that the finished code never uses, and our rules still count it.\n"
         "Written by `homm4 vc6 check --write`.")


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


def costs(found: il.Unit, roots: list[trace.Root], count: Counter) -> list[str]:
    used = [body for body in found.bodies if body.name or body.stored is not None]
    count["functions"] += len(used)
    count["unused functions"] += len(found.bodies) - len(used)
    wrong = [f"{body.name}: {body.cost} tuples, the record says {body.stored}"
             for body in used if body.name is None or body.stored != body.cost]
    own = {body.name: body.cost for body in used if body.name}
    for root in roots:
        count["compiled functions"] += 1
        name, cost = root.function.name, root.function.cost
        if own.get(undecorated(name)) != cost:
            wrong.append(f"{name}: {own.get(undecorated(name))} tuples, the second pass read {cost}")
    return wrong


def decisions(unit: str, roots: list[trace.Root], count: Counter) -> list[str]:
    known, wrong = trace.rules(unit), []
    for root in roots:
        replayed = trace.Replay(root, known)
        wrong += [f"{root.function.name}: {text}" for text in replayed.wrong]
        count["calls"] += len(replayed.decisions)
        count["copies"] += sum(one.reason is None for one in replayed.decisions)
        count["budgets"] += sum(one.call.site is not None for one in replayed.decisions)
    return wrong


def jumps(unit: str, count: Counter) -> list[str]:
    replayed = flow.of(unit)
    count.update(replayed.count)
    return replayed.wrong


def registers(unit: str, count: Counter) -> list[str]:
    replayed = allocation.of(unit)
    count.update(replayed.count)
    return replayed.wrong


@cache
def rules(compiler: str) -> str:
    """The hash of the places in a compiler and of the modules of homm4.vc6 that this one uses, and those use."""
    found, open_ = set(), [sys.modules[__name__]]
    while open_:
        module = open_.pop()
        if module not in found:
            found.add(module)
            open_ += [one for one in vars(module).values()
                      if isinstance(one, ModuleType) and one.__name__.startswith(f"{__package__}.")]
    paths = [places.OUT / compiler / "places.tsv", *sorted(Path(module.__file__) for module in found)]
    return hashlib.sha256(b"".join(path.read_bytes() for path in paths)).hexdigest()


def key(unit: str) -> str:
    return f"{shim.wanted(unit)}rules {rules(sources()[unit].compiler)}\n"


def stored(unit: str, wanted: str) -> dict | None:
    """What an earlier run found, when it is still true."""
    record = shim.UNITS / unit / "check.json"
    found = json.loads(record.read_text()) if record.is_file() else {}
    return found if found.get("key") == wanted else None


def check(unit: str, wanted: str) -> dict:
    """The numbers and the differences of a unit, or why it cannot be read. Only the first is stored."""
    count = Counter(units=1)
    try:
        found, roots = il.of(unit), trace.of(unit)
        wrong = replay(unit) + costs(found, roots, count) + decisions(unit, roots, count) \
            + jumps(unit, count) + registers(unit, count)
    except (Exception, SystemExit) as error:            # the other units are checked all the same
        return {"unread": str(error) if isinstance(error, SystemExit) else repr(error)}
    result = {"key": wanted, "count": count, "wrong": wrong}
    if key(unit) == wanted:                             # no source was changed meanwhile
        (shim.UNITS / unit / "check.json").write_text(json.dumps(result))
    return result


def results(units: list[str], fresh: bool) -> tuple[dict[str, dict], int]:
    """What there is to say about each unit, and how many of them were checked for it now."""
    keys = {unit: key(unit) for unit in units}
    found = {unit: None if fresh else stored(unit, keys[unit]) for unit in units}
    open_ = [unit for unit in units if found[unit] is None]
    if not open_:
        return found, 0
    for compiler in sorted({sources()[unit].compiler for unit in open_}):
        control(compiler, next(unit for unit in open_ if sources()[unit].compiler == compiler))
    # What several units share is made before they are checked side by side.
    for header in sorted({cc.header_of(cc.flags_of(unit), "/Yu") for unit in open_} - {None}):
        shim.direct(cc.maker(header))
    with ProcessPoolExecutor(TOGETHER) as pool:
        found.update(zip(open_, pool.map(check, open_, [keys[unit] for unit in open_])))
    return found, len(open_)


def run(args: argparse.Namespace) -> int:
    units = args.unit or tables.game_units()
    if args.write and args.unit:
        raise SystemExit("[vc6] --write needs all units: name none")
    found, now = results(units, args.fresh)
    count, failed, unread = Counter(), 0, []
    known = {(row["unit"], row["difference"]) for row in tsv.read(KNOWN)}
    wrong = {(unit, text) for unit in units for text in found[unit].get("wrong", ())}
    for unit in units:
        if "unread" in found[unit]:
            unread.append(unit)
            print(f"[vc6] {unit} cannot be read: {found[unit]['unread']}")
            continue
        count.update(found[unit]["count"])
        failed += bool(found[unit]["wrong"])
        for text in [text for text in found[unit]["wrong"] if (unit, text) not in known][:5]:
            print(f"[vc6] {unit}: {text}")
    ends = {what: count[f"end {what}"] + count[f"front {what}"] for what in ("joined", "too small", "different")}
    proofs = {"function": count["functions"], "budget": count["budgets"], "joined end": ends["joined"],
              "copied exit": count["exit copied"], "group": count["groups"], "temporary in turn": count["in turn"],
              "temporary where wanted": count["wanted"], "value taken out": count["split"], "place in the frame": count["bins"],
              "pair that a hash decides": count["pairs by hash"]}
    if missing := [what for what, found in proofs.items() if not found]:
        raise SystemExit(f"[vc6] {count['units']} units, {failed or 'none'} with a difference, but they prove nothing about: "
                         f"{', '.join(missing)}. Name more units, or none for all")
    print(f"""[vc6] {count['units']} units, {failed or 'none'} with a difference, {len(wrong & known):,} known and {len(wrong - known) or 'none'} new; {now:,} checked now, {len(units) - now:,} as stored
[vc6]   objects    {count['units']} the same with the traced compiler, and again from the saved streams
[vc6]   costs      {count['functions']:,} functions, {count['compiled functions']:,} of them compiled; {count['unused functions']:,} more are unused and have no record
[vc6]   decisions  {count['calls']:,} calls, {count['copies']:,} replaced by a copy; {count['budgets']:,} budgets
[vc6]   ends       {sum(ends.values()):,} pairs of jumps, {ends['joined']} joined, {ends['too small']} left for their size; {count['fall joined'] + count['fall different']:,} jumps with the code in front of their label, {count['fall joined']:,} joined
[vc6]   exits      {count['exit copied'] + count['exit left'] + count['exit moved']:,} blocks, {count['exit copied']:,} copied, {count['exit moved']} moved; {count['depends']} of all these depend on the frame of the function before
[vc6]   operands   {count['pairs']:,} pairs in order, {count['pairs by hash']:,} by their hashes; {count['variables ranked']:,} hashes of variables, {count['values ranked']:,} of values
[vc6]   registers  {count['groups']:,} groups by the cost of {8 * count['groups']:,} registers, their priorities from {count['blocks']:,} blocks, {count['sets']:,} sets of registers left; {count['temporaries']:,} temporaries, {count['in turn']:,} in turn, {count['wanted']:,} where wanted, {count['taken from another value']} taken from another value, which has no rule; {count['split']:,} values taken out of an instruction
[vc6]   frames     {count['values']:,} values in {count['bins']:,} places""")
    if unread:
        raise SystemExit(f"[vc6] {len(unread)} of {len(units)} units cannot be read: {', '.join(unread)}")
    if args.write:
        tsv.write(KNOWN, ["unit", "difference"], sorted(wrong), ABOUT)
        return 0
    if gone := {row for row in known - wrong if row[0] in units}:
        print(f"[vc6] {len(gone)} rows of {KNOWN.relative_to(ROOT)} are no longer true: `homm4 vc6 check --write`")
    return int(bool(wrong - known))
