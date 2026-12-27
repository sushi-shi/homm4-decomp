"""homm4.census.run - what the executable alone says about .text: `homm4 census`.

    build/gen/link_view.exe  -->  config/retail/functions.tsv     start, size, code
                             -->  config/retail/relocs.tsv        absolute relocations
                             -->  config/retail/runtime-map.tsv   names of the C and C++ runtime

Prints the counts; `--write` replaces the tables. Takes about a minute.
"""
from __future__ import annotations

import argparse
from pathlib import Path

from homm4.census import relocs
from homm4.census.functions import Census
from homm4.core import image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW

BANNER = f"Written by `homm4 census --write` from the link view of {Path(image.pin()["path"]).name}. Do not edit.\n\n"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 census", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true", help="replace the tables in config/retail")
    args = parser.parse_args(argv)
    census = Census(Pe(VIEW)).run()
    sites = relocs.sites(census)
    named = [function for function in census.library.values() if function.name]
    inside = [rva for body in census.bodies for rva in census.data if body.start < rva < body.last]
    kinds = list(sites.values())
    print(f"[census] functions: {len(census.bodies):,}, of them {len(census.library):,} of the runtime")
    print(f"[census] exception band from {census.eh.start:#x}: "
          f"{len(census.eh.funclets):,} funclets, {len(census.eh.stubs):,} stubs")
    print(f"[census] relocations: {kinds.count('code'):,} in code, {kinds.count('switch'):,} in switch tables")
    print(f"[census] {len(inside)} dwords of the data look like addresses inside a function; taken as numbers")
    for low, high in census.unread:
        print(f"[census] UNREAD {low:#x} to {high:#x}: no instruction there")
    if not args.write:
        return 0
    tsv.write(tables.FUNCTIONS, ["rva", "size", "code"],
              ((f"{b.start:#x}", f"{b.last - b.start:#x}", f"{b.end - b.start:#x}") for b in census.bodies),
              BANNER + "Every function of .text in front of the exception band. `size` counts its\n"
                       "switch tables, which stand behind `code` bytes of instructions.")
    tsv.write(tables.RELOCS, ["site_rva", "kind"],
              ((f"{rva:#x}", "dir32") for rva in sorted(sites)),
              BANNER + "The 4-byte fields of .text that hold an absolute address.")
    tsv.write(tables.RUNTIME_MAP, ["rva", "name", "library", "member"],
              ((f"{f.rva:#x}", f.name, f.library, f.member) for f in named),
              BANNER + "Functions of the C and C++ runtime, named by the library section with the\n"
                       "same bytes. Functions whose bytes several library sections have are absent.")
    print(f"[census] wrote {', '.join(p.name for p in (tables.FUNCTIONS, tables.RELOCS, tables.RUNTIME_MAP))}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
