"""homm4 vc6 - look into Visual C++ 6: what its two passes hand over, what it decides, and where in its code.

  places             find the places named in config/vc6/names.tsv in every build of the DLLs, and check them
  disasm PLACE       code of a DLL with the names of config/vc6/names.tsv; PLACE is a name or 0x<rva>

docs/vc6/README.md describes the parts and the order in which they depend on each other.
"""
from __future__ import annotations

import argparse


def main(argv: list[str] | None = None) -> int:
    from homm4.core.project import SPEC
    from homm4.vc6 import places, read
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

    args = parser.parse_args(argv)
    return args.run(args)
