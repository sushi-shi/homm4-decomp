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
  disasm TARGET      one function with its symbols. Every function of the executable has a retail side;
                     --base shows ours, --source ours under its source lines, --blocks the blocks
  xref TARGET        who calls or refers to it; --callees what it refers to
  rva ADDR           what is at an address

rc: 0 = answered or equal, 1 = differs, 2 = error.
"""
from __future__ import annotations

import argparse


def main(argv: list[str] | None = None) -> int:
    from homm4.sema import diff, read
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
    one.set_defaults(run=diff.run)

    one = commands.add_parser("disasm")
    one.add_argument("target")
    one.add_argument("--base", "--candidate", action="store_true")
    one.add_argument("--range", metavar="START:END")
    for name in ("--source", "--blocks", "--verbose", "--no-build"):
        one.add_argument(name, action="store_true")
    one.set_defaults(run=read.disasm)

    one = commands.add_parser("xref")
    one.add_argument("target")
    one.add_argument("--callees", action="store_true")
    one.set_defaults(run=read.xref)

    one = commands.add_parser("rva")
    one.add_argument("target")
    one.set_defaults(run=read.rva)

    args = parser.parse_args(argv)
    return args.run(args)
