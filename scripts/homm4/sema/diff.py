"""homm4.sema.diff - our function against the executable's.

Both sides are the normalised objects that objdiff scores, through one llvm-objdump.
"""
from __future__ import annotations

import argparse
import difflib

from homm4.match import status
from homm4.sema import compare, listing
from homm4.sema.function import Function, Index, die


def scoped(text: str, spec: str | None) -> str:
    if not spec:
        return text
    try:
        return listing.slice_local_range(text, listing.parse_local_range(spec))
    except ValueError as error:
        die(f"invalid range {spec!r}: {error}")


def hint(function: Function) -> None:
    """A masked view with nothing to show on a function below 100%."""
    score = function.score
    if score is not None and score < 100.0:
        print(f"[but this function is {status.percent(score)}%, not 100: this view masks address operands and branch "
              f"displacements. Try `homm4 sema diff {function.rva + function.index.image.base:#x} --why-bytes`]")


def summary(function: Function, base: str, target: str, verbose: bool, why_bytes: bool) -> bool:
    flow = ("call", "jmp", "ind")
    ours, theirs = compare.ref_seq(base)[0], compare.ref_seq(target)[0]
    census = listing.skeleton_census(listing.cfg(base), listing.cfg(target))
    branches = compare.branches_compare(compare.branch_insns(base), compare.branch_insns(target))
    calls = compare.refs_compare([ref for ref in ours if ref[1] in flow], [ref for ref in theirs if ref[1] in flow])
    relocs = compare.refs_compare(ours, theirs)
    divergence = compare.first_divergence(base, target)
    lines = function.source_map()
    if lines is None:
        source = "(none: the compiler made this function)"
    else:
        first = compare.source_diff(base, target, lines)[2]
        source = f"{lines.source}:{first.line} | {first.text}" if first else "(none - no divergent statement)"
    rows, agree, _ = compare.summary_lines({
        "rva": function.rva + function.index.image.base, "name": function.name, "unit": function.unit,
        "pct": function.score, "census": census, "branches": branches, "calls": calls, "relocs": relocs,
        "asm": compare.masked_asm_delta(base, target), "divergence": divergence, "source": source,
        "why_bytes": why_bytes, "findings": function.findings})
    print("\n".join(compare.summary_verbose(rows, census, branches, calls, relocs) if verbose else rows))
    if why_bytes and divergence is not None:
        print("\n".join(compare.render_divergence(divergence)))
    print("[all views agree]" if agree else "[views differ]")
    return agree


def show(function: Function, args: argparse.Namespace) -> bool:
    """Print the view; whether the sides agree in it."""
    if bool(args.base_range) != bool(args.target_range) or args.range and args.base_range:
        die("use --range for both sides, or --base-range together with --target-range")
    base = scoped(function.base, args.base_range or args.range)
    target = scoped(function.target, args.target_range or args.range)
    address = function.rva + function.index.image.base
    if args.branches:
        return compare.branch_view(base, target, address, function.name, args.verbose) == 0
    if args.calls or args.relocs:
        text, agree = compare.refs_view(base, target, address, function.name, args.calls, args.verbose)
        print(text, end="")
        return agree
    if args.summary or args.why_bytes:
        return summary(function, base, target, args.verbose, args.why_bytes)
    if args.source:
        if lines := function.source_map():
            text, exact, _ = compare.source_diff(base, target, lines, args.verbose)
            print(text, end="")
            return exact
        print("[the compiler made this function: no statements to label; showing the block-structure diff]")
    if args.asm:
        ours, theirs = listing.norm(base), listing.norm(target)
        if ours == theirs:
            print(f"identical asm ({len(theirs)} rows; addresses masked)")
            hint(function)
            return True
        print(f"[asm diff: BASE (compiled) vs TARGET (retail) @ {address:#x} {function.name}; "
              "addresses masked as <addr>]")
        context = max(len(ours), len(theirs)) if args.verbose else 3
        print("\n".join(difflib.unified_diff(ours, theirs, "base", "target", n=context, lineterm="")))
        return False
    text, exact = (listing.blocks_diff(base, target) if args.verbose
                   else listing.skeleton_diff(listing.cfg(base), listing.cfg(target)))
    print(text, end="")
    if exact:
        hint(function)
    return exact


def run(args: argparse.Namespace) -> int:
    from homm4.sema.second_target import SecondFunction
    index, agree, kind = Index(), True, SecondFunction if args.second_target else Function
    for selector in args.target:
        if len(args.target) > 1:
            print(f"[selector: {selector}]")
        agree &= show(kind(index, selector, not args.no_build), args)
    return 0 if agree else 1
