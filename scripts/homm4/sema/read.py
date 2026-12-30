"""homm4.sema.read - look at the executable: disasm, xref, rva."""
from __future__ import annotations

import argparse
import re
import struct

from homm4.core import tables
from homm4.sema import listing
from homm4.sema.function import Function, Index, SourceMap, die


def with_source(text: str, lines: SourceMap) -> str:
    out = []
    for offset, row in listing.lite_rows(text):
        if offset is not None:
            out += [lines.heading(statement) for statement in lines.heads_at(offset)]
        out.append(row)
    return "\n".join(out) + "\n"


def with_names(text: str, index: Index) -> str:
    """The rows of a listing; behind a row that calls or takes `fn_<va>` stands the function's imported name."""
    out = []
    for row in text.splitlines():
        found = [name for title in re.findall(r"\bfn_[0-9a-f]+\b", row) if (name := index.imported(title)) != title]
        out.append(f"{row}    ; {', '.join(found)}" if found else row)
    return "\n".join(out) + "\n"


def disasm(args: argparse.Namespace) -> int:
    ours = args.base or args.source
    function = Function(Index(), args.target, ours and not args.no_build)
    text = function.base if ours else function.target
    if args.range:
        text = listing.slice_local_range(text, listing.parse_local_range(args.range))
    print(f"[disasm {'BASE (compiled)' if ours else 'TARGET (retail)'}: {function.index.imported(function.name)} [{function.unit}] @ "
          f"{function.rva + function.index.image.base:#x}, {function.size} B]")
    if args.blocks:
        print(listing.blocks(text, skeleton=not args.verbose), end="")
    elif args.source and (lines := function.source_map()):
        print(with_source(text, lines), end="")
    else:
        print(with_names(text if args.verbose else listing.lite(text), function.index), end="")
    return 0


class References:
    """Every call and every relocated field of .text, once read from the image."""

    def __init__(self, index: Index):
        self.index, image = index, index.image
        self.sites: list[tuple[int, int, str]] = []         # site, target, kind
        for function in tables.functions():
            data = image.read(function.rva, function.code)
            for at in range(len(data) - 4):
                if data[at] in (0xE8, 0xE9):
                    target = function.rva + at + 5 + struct.unpack_from("<i", data, at + 1)[0]
                    if target in index.functions and not function.rva <= target < function.rva + function.size:
                        self.sites.append((function.rva + at, target, "call" if data[at] == 0xE8 else "jmp"))
        self.sites += [(site, image.dword(site) - image.base, "data") for site in tables.relocs()]

    def to(self, rva: int) -> list[tuple[int, str]]:
        return sorted((site, kind) for site, target, kind in self.sites if target == rva)


def xref(args: argparse.Namespace) -> int:
    index = Index()
    if args.callees:
        function = Function(index, args.target, False)
        print(f"[callees of {function.name} [{function.unit}]]")
        for offset, _, _, relocs in listing.reloc_rows(function.target):
            for site, kind, name in relocs:
                print(f"  +{offset:03x}  {'call' if kind == 'REL32' else 'data'}  {name}")
        return 0
    rva, base = index.rva(args.target), index.image.base
    found = References(index).to(rva)
    print(f"[{len(found)} references to {index.title(rva) if rva in index.functions else f'{rva + base:#x}'}]")
    seen = {}
    for site, kind in found:
        seen.setdefault((index.owner(site), kind), []).append(site)
    for (owner, kind), sites in sorted(seen.items(), key=lambda item: item[1]):
        place = f"{tables.unit_of(owner):<28} {owner + base:#x}  {index.imported(index.title(owner))}" if owner is not None else "-"
        print(f"  {kind:<5}{len(sites):>3}x  {place}")
    return 0


def rva(args: argparse.Namespace) -> int:
    index = Index()
    at, image = index.rva(args.target), index.image
    section = image.section_at(at)
    if section is None:
        die(f"{args.target} is outside the executable")
    print(f"va {at + image.base:#x}  rva {at:#x}  section {section.name}")
    if section.name != ".text":
        data = tables.data_names().get(at)
        print(f"  name      {data or '-'}\n  bytes     {image.read(at, min(32, section.end - at)).hex(' ')}")
        if text := image.cstring(at):
            print(f"  string    {text.decode('latin-1')!r}")
        return 0
    owner = index.owner(at)
    print(f"  unit      {tables.unit_of(at)}")
    if owner is None:
        print("  no function: padding, or a piece of the exception band (build/gen/funclets.tsv)")
        return 0
    name = tables.names().get(owner)
    print(f"  function  {index.title(owner)}  +{at - owner:#x} of {index.functions[owner].size:#x}")
    if name:
        print(f"  imported  tier {name.tier}, {name.kind}, object {name.unit}: {name.name}")
    return 0
