"""homm4 vc6 - look into Visual C++ 6: what its two passes hand over, what it decides, and where in its code.

  places             find the places named in config/vc6/names.tsv in every build of the DLLs, and check them
  predict-inline TARGET...  every call of a function in order: replaced by a copy or not, why, and whether the original
                     has a call there. TARGET as for `homm4 sema`; --all shows the copies inside of copies. Ask for
                     several functions at once: each unit is built and read once; --out DIR writes DIR/ADDRESS.txt
  flow TARGET        the equal ends of blocks that were joined or left, the exits that were copied to the jumps, and
                     whether the function compiled before decided it
  registers TARGET   the first value of a function that has another register or another place in the frame than in the
                     original, and what decided it: order, priority, costs, turn, or size and references
  states TARGET...   take the decisions of the compiler differently, one at a time, until the function is the original's: says
                     what kind of thing the source lacks
  symbols [UNIT...]  how many more symbols could stand in front of the units, by the order of operands in exact functions
  cb UNIT [FUNCTION] the cost of functions, by which calls are inlined or not; --lines for each source line, --calls for
                     what was decided about each call, also in functions that LINK dropped
  costs UNIT...      the costs of the inline functions that up to 12 units see, into config/inlines/game.tsv
  il UNIT FUNCTION   the tuples that the first pass made of a function, under its source lines
  check [UNIT...]    prove the tools on units with source, all without an argument
  disasm PLACE       code of a DLL with the names of config/vc6/names.tsv; PLACE is a name or 0x<rva>

docs/vc6/README.md describes the parts and the order in which they depend on each other.
"""
from __future__ import annotations

import argparse
from pathlib import Path


def main(argv: list[str] | None = None) -> int:
    from homm4.core import image
    from homm4.core.project import SPEC, sources
    from homm4.vc6 import check, flow, il, places, predict, read, registers, states, symbols
    parser = argparse.ArgumentParser(prog="homm4 vc6", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    compiler = argparse.ArgumentParser(add_help=False)
    compiler.add_argument("--compiler", choices=places.SPEC["builds"], default=SPEC["toolchain"]["default"])

    one = commands.add_parser("places")
    one.set_defaults(run=places.run)

    one = commands.add_parser("disasm", parents=[compiler])
    one.add_argument("place")
    one.add_argument("--dll", default="C2.DLL")
    one.add_argument("--size", type=lambda text: int(text, 0), default=0x80)
    one.set_defaults(run=read.disasm)

    one = commands.add_parser("predict-inline", description=predict.__doc__,
                              formatter_class=argparse.RawDescriptionHelpFormatter)
    one.add_argument("target", nargs="+", help="several at once cost little more than one: each unit is built and read once")
    one.add_argument("--all", action="store_true")
    one.add_argument("--out", type=Path, metavar="DIR", help="write DIR/ADDRESS.txt for each function instead")
    one.set_defaults(run=predict.run)

    one = commands.add_parser("flow", aliases=["why-branch"], description=flow.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    one.add_argument("target")
    one.set_defaults(run=flow.run)

    one = commands.add_parser("registers", aliases=["why-reg"], description=registers.__doc__,
                              formatter_class=argparse.RawDescriptionHelpFormatter)
    one.add_argument("target")
    one.set_defaults(run=registers.run)

    one = commands.add_parser("states", description=states.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    one.add_argument("target", nargs="+")
    one.add_argument("--jobs", type=int, default=states.JOBS)
    one.add_argument("--seconds", type=float, default=float("inf"), help="stop then; the next run goes on from there")
    one.set_defaults(run=states.run)

    one = commands.add_parser("symbols", description=symbols.__doc__,
                              formatter_class=argparse.RawDescriptionHelpFormatter)
    one.add_argument("unit", nargs="*")
    one.add_argument("--table", action="store_true", help="the witnesses as the table of docs/vc6/state-oracle.md")
    one.set_defaults(run=symbols.run)

    one = commands.add_parser("cb")
    one.add_argument("unit", choices=sources(), metavar="unit")
    one.add_argument("function", nargs="?")
    one.add_argument("--lines", action="store_true")
    one.add_argument("--calls", action="store_true")
    one.set_defaults(run=lambda args: predict.show_calls(args) if args.calls else il.show_costs(args))

    one = commands.add_parser("costs")
    one.add_argument("unit", nargs="+", choices=sources(), metavar="unit")
    one.set_defaults(run=il.enter_costs)

    one = commands.add_parser("il")
    one.add_argument("unit", choices=sources(), metavar="unit")
    one.add_argument("function")
    one.set_defaults(run=il.show_tuples)

    one = commands.add_parser("check", description=check.__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    one.add_argument("unit", nargs="*")
    one.add_argument("--fresh", action="store_true", help="also check the units whose result is stored")
    one.add_argument("--write", action="store_true", help="write the list of known differences again")
    one.set_defaults(run=check.run)

    args = parser.parse_args(argv)
    if not image.IS_GAME and args.command in {"check", "costs", "symbols"}:
        parser.error(f"{args.command} needs the game's compiler tables")
    return args.run(args)
