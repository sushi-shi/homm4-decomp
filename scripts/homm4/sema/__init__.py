"""homm4 sema - read and compare functions.

TARGET is 0x<va>, 0x<rva>, fn_<va>, a decorated name, or `name` / `class::name`
when only one function has it.

  diff TARGET...     our function against the executable's. The unit is built first; --no-build
                     compares the last built objects.
      (default)      block skeleton: one row per block, flow and size marks
      --structure    the same, spelled out; --verbose adds the block bodies
      --asm          flat masked unified asm diff
      --branches     conditional branches in order: signedness, polarity, target
      --source       the block diff under our source lines
      --calls --relocs   references in order: kind, symbol, addend
      --summary      every view's verdict and the next view to run
      --why-bytes    --summary and the first place where the bytes differ
      --range START:END | --base-range ... --target-range ...    offsets in the function, end exclusive
      --second-target    ours from the compiler of the Traditional Chinese edition against that program, in any of these views:
                     `homm4 second-target --help`
  disasm TARGET      one function with its symbols. Every function of the executable has a retail side;
                     --base shows ours, --source ours under its source lines, --blocks the blocks
  read TARGET...     functions of the executable in short form: names undecorated, strings in clear, one line for each
                     stretch without a branch, inlined string code folded. `eax=[esi+0x4]` is mov, `>eax` is push
  c TARGET...        Ghidra's C of functions of the executable
  find REGEX...      functions by name, with address, size and unit; then inline ones, which only the debug build kept
  xref TARGET        who calls or refers to it; --callees what it refers to
  rva ADDR           what is at an address
  shape [TARGET...]  our source against the debug build of October 2002: is it as long, and are its calls at the
                     same offsets, when compiled with that build's flags? Evidence only: no score and no
                     ledger knows of it. That build is older than Complete, so a difference can be a real change.
                     TARGET is a unit or a function, inlined functions and members of class templates too;
                     without one, every unit with source. One function shows the place of the first difference
                     with our source lines, and with --verbose all calls. --helpers names, for each unit, the inline
                     functions it used first in 2002 and ours does not call, those only ours calls, and the
                     functions with fewer calls than there: a helper is written out in one of them
  first [UNIT...]    inline functions and templates that a unit of ours uses, but its object of the debug build did not: the map
                     lists each under its first user, and the unit was linked before that one. Without a unit, all of them
  inlines TARGET...  the inline functions, helpers and macros that may be written out by hand in a unit or a function, and the
                     ledger of what somebody has read: `homm4 sema inlines --help`
  forms FUNCTION FILE   many forms of one function in one compile, against the debug build of 2002 and then against Complete
  open [UNIT...]        the functions that 2002 has in another form, and what was tried with each; --write-readme makes a page
  dropped [UNIT...]     the functions of ours that LINK drops and that no other program confirms; --write-readme makes a page
  frame FUNCTION...     which locals lay within 0x80 bytes of EBP in 2002, worked out from the distances between the calls

rc: 0 = answered or equal, 1 = differs, 2 = error.
"""
from __future__ import annotations

import argparse


def main(argv: list[str] | None = None) -> int:
    from homm4.core import image
    from homm4.sema import brief, diff, dropped, first, forms, frame, inlines, open_forms, read, shape
    parser = argparse.ArgumentParser(prog="homm4 sema", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)

    one = commands.add_parser("diff")
    one.add_argument("target", nargs="+")
    view = one.add_mutually_exclusive_group()
    view.add_argument("--structure", "--blocks", "--skeleton", action="store_true")
    for name in ("--asm", "--branches", "--source", "--calls", "--relocs", "--summary", "--why-bytes"):
        view.add_argument(name, action="store_true")
    for name in ("--range", "--base-range", "--target-range"):
        one.add_argument(name, metavar="START:END")
    one.add_argument("--no-build", action="store_true")
    one.add_argument("--verbose", action="store_true")
    one.add_argument("--second-target", action="store_true")
    one.set_defaults(run=diff.run)

    one = commands.add_parser("disasm")
    one.add_argument("target")
    side = one.add_mutually_exclusive_group()
    side.add_argument("--base", "--candidate", action="store_true")
    side.add_argument("--target", dest="retail", action="store_true", help="the executable's side, as without an option")
    one.add_argument("--range", metavar="START:END")
    for name in ("--source", "--blocks", "--verbose", "--no-build"):
        one.add_argument(name, action="store_true")
    one.set_defaults(run=read.disasm)

    for name, run in (("read", brief.read), ("c", brief.c)):
        one = commands.add_parser(name)
        one.add_argument("target", nargs="+")
        one.set_defaults(run=run)

    one = commands.add_parser("find")
    one.add_argument("pattern", nargs="+")
    one.add_argument("--decorated", action="store_true")
    one.add_argument("--limit", type=int, default=60)
    one.set_defaults(run=brief.find)

    one = commands.add_parser("xref")
    one.add_argument("target")
    one.add_argument("--callees", "--calls", action="store_true")
    one.set_defaults(run=read.xref)

    one = commands.add_parser("rva")
    one.add_argument("target")
    one.set_defaults(run=read.rva)

    one = commands.add_parser("shape", description=shape.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    one.add_argument("target", nargs="*")
    one.add_argument("--verbose", action="store_true")
    one.add_argument("--helpers", action="store_true")
    one.set_defaults(run=shape.run)

    first.options(commands.add_parser("first", description=first.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))
    inlines.options(commands.add_parser("inlines", description=inlines.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))
    forms.options(commands.add_parser("forms", description=forms.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))
    frame.options(commands.add_parser("frame", description=frame.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))

    dropped.options(commands.add_parser("dropped", description=dropped.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))
    open_forms.options(commands.add_parser("open", description=open_forms.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))

    args = parser.parse_args(argv)
    if not image.IS_GAME and getattr(args, "second_target", False):
        parser.error("--second-target compares the game with the Traditional Chinese edition")
    if not image.IS_GAME and args.command not in {"diff", "disasm", "read", "find", "xref", "rva"}:
        parser.error(f"{args.command} needs the game's evidence tables")
    return args.run(args)
