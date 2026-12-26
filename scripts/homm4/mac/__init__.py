"""homm4 mac - which helpers the Mac program of Heroes IV still calls where our source calls none. A list of suggestions.

    homm4 mac calls UNIT|0xVA|FUNCTION     the calls of the Mac function beside all that ours calls, helpers in helpers too
    homm4 mac leads [UNIT...] [--top N]    remake the lists and print the first rows, of all units or of these
    homm4 mac pairs [--write]              pair the functions of both programs anew; three minutes
    homm4 mac folded [UNIT...]             calls of ours by another name than the Mac's, of functions that Complete has in one

CodeWarrior left many calls of small functions standing that Visual C++ copied into the caller, and our debug objects name every helper
that our source calls. So a call there that ours reaches nowhere can be a helper that we wrote out. It proves nothing:

1.  The Mac shows the least that the original had, not the original. Both compilers copy helpers:

        source          decomp() { a(); }    a() { b(); b(); }    b() { c(); }
        Mac             decomp() { b(); b(); }
        Windows         decomp() { c(); c(); }

    So a call has no row if ours reaches the function through any chain of helpers: `a();` agrees with `b(); b();` there. Never write the
    inner calls in place of an outer helper because the Mac shows them, and never shape a function after the Mac. A call that the Mac
    lacks says nothing. The other way round, `b(); b();` in several functions can be an `a` that both compilers copied: groups.tsv.
2.  The versions differ. The Mac program is 2.2.2, Complete is 3.0, the debug build of October 2002 is older than both. A call that only
    the Mac has can be code that changed. The US program of 2.2 for Windows tells where it can: if Complete still has its code, the version
    is not the reason.
3.  The Mac has code of its own: it calls another system, and with the other byte order it reads and writes numbers one by one where
    Windows takes a whole array.
4.  A pair of functions can be wrong. `calls` shows whether the rest of the function agrees.

Look at each row beside Complete, 2002 and the Chinese program before the source changes. Complete's own code decides, then 2002, which
copied nothing (`homm4 sema inlines`, `homm4 sema shape`), and the Mac last. What became of a row goes into config/reviews/mac.tsv.

    leads.tsv       meaning
    state           suggested; type: ours calls another overload or instance of the same function; cannot be told: ours calls functions
                    there that have no pair yet, one of them may be it, or the reason says; version may differ: Complete has not the
                    code of 2.2, or nothing tells and other calls or texts differ, too; taken, refused: read
    helper, size    the function that is called: its offset in the Mac program and its bytes there
    callers         how many functions there call it. Many callers and no name come first: one helper, many places
    name, fits      ours, if it has a pair; else inline functions of 2002 that our source lacks, with about that size and that many calls
    times           how often the function calls it
    2002            what the debug build has at that place: the function is not in 2002; or so many calls where ours has so many, and so
                    many bytes more. It copied nothing, so a call that we lack makes its number larger; such rows and those that it
                    cannot judge come first. A place that is equal has no row
    reason          why it cannot be told; or that ours reaches the call only through a function of another unit, perhaps an inline one
    same            the other calls and the texts of both functions agree
    us-2.2          1.000: Complete still has the code of 2.2

Needs `homm4 init --mac-pef FILE`, and `--us-2.2-exe FILE` for the version. Nothing here is compiled or scored.
"""
from __future__ import annotations

import argparse


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(prog="homm4 mac", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    verbs = parser.add_subparsers(dest="verb", required=True, metavar="VERB")
    calls = verbs.add_parser("calls", help="the calls of a function in both programs")
    calls.add_argument("target", help="a unit, an address of Complete, or a function")
    leads = verbs.add_parser("leads", help="calls there that our source does not make")
    leads.add_argument("units", nargs="*", metavar="UNIT")
    leads.add_argument("--top", type=int, default=30, metavar="N", help="how many rows to print (30)")
    folded = verbs.add_parser("folded", help="calls of a folded function by another name than the Mac's")
    folded.add_argument("units", nargs="*", metavar="UNIT")
    pairs = verbs.add_parser("pairs", help="pair the functions of both programs")
    pairs.add_argument("--write", action="store_true", help="write config/retail/mac-pairs.tsv")
    args = parser.parse_args(argv)
    from homm4.mac import program
    if not program.PATH.is_file():
        raise SystemExit(f"[mac] {program.ROW['path']} is missing: `homm4 init {program.ROW['option']} FILE` stages the {program.ROW['name']}")
    if args.verb == "calls":
        from homm4.mac import calls
        return calls.show(args.target)
    if args.verb == "folded":
        from homm4.mac import calls
        return calls.folded(args.units)
    if args.verb == "leads":
        from homm4.mac import leads
        return leads.run(args.units, args.top)
    from homm4.mac import pairs
    found = pairs.find()
    if args.write:
        pairs.write(found)
    return 0
