"""homm4.vc6.read - disassemble a DLL of the compiler with the names of its places."""
from __future__ import annotations

import argparse

from homm4.vc6 import places


def disasm(args: argparse.Namespace) -> int:
    named = {found.rva: found.name for (dll, _), found in places.places(args.compiler).items() if dll == args.dll}
    code = places.code(args.compiler, args.dll)
    start = (int(args.place, 16) if args.place.startswith("0x")
             else places.place(args.compiler, args.dll, args.place).rva)
    print(f"[{args.compiler} {args.dll} {start:#x}]")
    item = code.item(start)
    while item < len(code.at) and code.at[item] < start + args.size:
        at, text = code.at[item], code.text[item]
        if at in named:
            print(f"{named[at]}:")
        to = code.jumps[item] if code.jumps[item] is not None else code.refers[item]
        note = "" if to is None else f"    ; {to:#x} {named.get(to, '')}".rstrip()
        print(f"  {at:6x}  {code.pe.read(at, code.size[item]).hex():<20}  {text}{note}")
        item += 1
    return 0
