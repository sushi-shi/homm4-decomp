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
"""
from __future__ import annotations

import argparse
from collections import Counter

from homm4.core.project import sources
from homm4.vc6 import allocation, flow, il, shim, trace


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


def places(unit: str, count: Counter) -> list[str]:
    replayed = allocation.of(unit)
    count.update(replayed.count)
    return replayed.wrong


def run(args: argparse.Namespace) -> int:
    units = args.unit or list(sources())
    count, failed, unread = Counter(), 0, []
    for compiler in sorted({sources()[unit].compiler for unit in units}):
        control(compiler, next(unit for unit in units if sources()[unit].compiler == compiler))
    for unit in units:
        try:
            found, roots = il.of(unit), trace.of(unit)
            wrong = replay(unit) + costs(found, roots, count) + decisions(unit, roots, count) \
                + jumps(unit, count) + places(unit, count)
            count["units"] += 1
        except (Exception, SystemExit) as error:        # the other units are checked all the same
            unread.append(unit)
            print(f"[vc6] {unit} cannot be read: {error if isinstance(error, SystemExit) else repr(error)}")
            continue
        failed += bool(wrong)
        for text in wrong[:5]:
            print(f"[vc6] {unit}: {text}")
    ends = {what: count[f"end {what}"] + count[f"front {what}"] for what in ("joined", "too small", "different")}
    proofs = {"function": count["functions"], "budget": count["budgets"], "joined end": ends["joined"],
              "copied exit": count["exit copied"], "group": count["groups"], "temporary in turn": count["in turn"],
              "temporary where wanted": count["wanted"], "value taken out": count["split"], "place in the frame": count["bins"],
              "pair that a hash decides": count["pairs by hash"]}
    if missing := [what for what, found in proofs.items() if not found]:
        raise SystemExit(f"[vc6] {count['units']} units, {failed or 'none'} with a difference, but they prove nothing about: "
                         f"{', '.join(missing)}. Name more units, or none for all")
    print(f"""[vc6] {count['units']} units, {failed or 'none'} with a difference
[vc6]   objects    {count['units']} the same with the traced compiler, and again from the saved streams
[vc6]   costs      {count['functions']:,} functions, {count['compiled functions']:,} of them compiled; {count['unused functions']:,} more are unused and have no record
[vc6]   decisions  {count['calls']:,} calls, {count['copies']:,} replaced by a copy; {count['budgets']:,} budgets
[vc6]   ends       {sum(ends.values()):,} pairs of jumps, {ends['joined']} joined, {ends['too small']} left for their size; {count['fall joined'] + count['fall different']:,} jumps with the code in front of their label, {count['fall joined']:,} joined
[vc6]   exits      {count['exit copied'] + count['exit left'] + count['exit moved']:,} blocks, {count['exit copied']:,} copied, {count['exit moved']} moved; {count['depends']} of all these depend on the frame of the function before
[vc6]   operands   {count['pairs']:,} pairs in order, {count['pairs by hash']:,} by their hashes; {count['variables ranked']:,} hashes of variables, {count['values ranked']:,} of values
[vc6]   registers  {count['groups']:,} groups by the cost of {8 * count['groups']:,} registers, their priorities from {count['blocks']:,} blocks, {count['sets']:,} sets of registers left; {count['temporaries']:,} temporaries, {count['in turn']:,} in turn, {count['wanted']:,} where wanted; {count['split']:,} values taken out of an instruction
[vc6]   frames     {count['values']:,} values in {count['bins']:,} places""")
    if unread:
        raise SystemExit(f"[vc6] {len(unread)} of {len(units)} units cannot be read: {', '.join(unread)}")
    return int(bool(failed))
