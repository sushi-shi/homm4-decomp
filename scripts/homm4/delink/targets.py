"""homm4.delink.targets - the retail half: one object for each unit, from the executable alone.

    link_view.exe + config/retail/{functions,relocs,link-order}.tsv
        -> partition check: every byte of .text has one place
        -> build/pdb/heroes4.pdb            (synthetic)
        -> vostok-delinker
        -> build/objdiff/raw/<unit>.obj     fn_401450, data_a4c100, ... : no name but the address
        -> build/gen/funclets.tsv           the pieces of the exception band and their functions

Nothing of our source, our objects or the imported names goes in, so a target
changes only when a table of the executable does.
"""
from __future__ import annotations

import argparse
import shutil
import subprocess
from pathlib import Path
from bisect import bisect_right

from homm4.census.eh import Band
from homm4.core import coff, image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT
from homm4.delink import eh_band, partition, synth_pdb

PDB = ROOT / image.path("build/pdb") / f"{Path(image.pin()['path']).stem}.pdb"
WORK = ROOT / image.path("build/delink")
RAW = ROOT / image.path("build/objdiff/raw")
FUNCLETS = ROOT / image.path("build/gen/funclets.tsv")


def numbers(objects: dict[str, coff.Coff], image: Pe) -> set[str]:
    """Take the relocations out of the fields that hold a number, and put the number back; the units that changed.

    The delinker takes a number for the variable that stands at that address. Which fields these are say numbers.tsv and, in
    a function of a library, the library's own object: the census has no relocation there (WS_BORDER, 0x800000, in MFC).
    """
    functions, runtime, wanted = tables.functions(), tables.runtime(), set(tables.relocs())
    starts, changed = [function.rva for function in functions], set()
    for unit, object_ in objects.items():
        for number, section in enumerate(object_.sections, 1):
            if not section.code:
                continue
            places = object_.defined(number)
            offsets = [symbol.value for symbol in places]
            for fixup in list(section.relocations):
                if fixup.kind != coff.DIR32:
                    continue
                symbol = places[bisect_right(offsets, fixup.offset) - 1]
                site = int(symbol.name.removeprefix("fn_"), 16) - 0x400000 + fixup.offset - symbol.value
                if site in wanted or not (site in tables.numbers() or functions[bisect_right(starts, site) - 1].rva in runtime):
                    continue
                section.relocations.remove(fixup)
                section.data = section.data[:fixup.offset] + image.read(site, 4) + section.data[fixup.offset + 4:]
                changed.add(unit)
    return changed


def check_relocations(objects: dict[str, coff.Coff]) -> int:
    """Every field of relocs.tsv inside a function has to be relocated in its target, and no other."""
    functions, sites = tables.functions(), tables.relocs()
    starts, expected = [function.rva for function in functions], set()
    for site in sites:
        function = functions[bisect_right(starts, site) - 1]
        if function.rva <= site < function.rva + function.size:
            expected.add(site)
    found = set()
    for object_ in objects.values():
        for number, section in enumerate(object_.sections, 1):
            if section.code:
                places = object_.defined(number)
                offsets = [symbol.value for symbol in places]
                for fixup in section.relocations:
                    if fixup.kind == coff.DIR32:
                        symbol = places[bisect_right(offsets, fixup.offset) - 1]
                        found.add(int(symbol.name.removeprefix("fn_"), 16) - 0x400000 + fixup.offset - symbol.value)
    if found != expected:
        examples = ", ".join(f"{site:#x}" for site in sorted(found ^ expected)[:8])
        raise SystemExit(f"[delink] {len(expected - found)} relocations are missing from the targets and "
                         f"{len(found - expected)} are not in relocs.tsv: {examples}")
    return len(found)


def main(argv: list[str] | None = None) -> int:
    argparse.ArgumentParser(prog="homm4 delink", description=__doc__,
                            formatter_class=argparse.RawDescriptionHelpFormatter).parse_args(argv)
    image = Pe(VIEW)
    band = Band(image)
    pieces = eh_band.pieces(image, band)
    if partition.check(image, pieces):
        raise SystemExit("[delink] .text has open bytes: correct config/retail/functions.tsv (`homm4 census`)")
    synth_pdb.write(image, band, PDB)
    shutil.rmtree(WORK, ignore_errors=True)
    subprocess.run(["vostok-delinker", "--pdb-path", str(PDB), "--exe-path", str(VIEW), "--output-path", str(WORK),
                    "--engine-path", synth_pdb.ENGINE, "--reloc-manifest", str(tables.RELOCS)],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    units = [unit.unit for unit in tables.link_order()]
    objects = {unit: coff.Coff.read(WORK / f"{unit}.c.obj") for unit in units}
    plain = numbers(objects, image)
    count = check_relocations(objects)
    changed = sum(tsv.write_if_changed(RAW / f"{unit}.obj", objects[unit].write() if unit in plain else
                                       (WORK / f"{unit}.c.obj").read_bytes()) for unit in units)
    for stale in RAW.glob("*.obj"):
        if stale.stem not in objects:
            stale.unlink()
    tsv.write(FUNCLETS, ["rva", "size", "owner", "state"],
              ((f"{p.rva:#x}", f"{p.size:#x}", f"{p.owner:#x}", p.state) for p in pieces))
    print(f"[delink] {len(units)} targets, {len(tables.functions()):,} functions, {count:,} absolute relocations; "
          f"{changed} targets changed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
