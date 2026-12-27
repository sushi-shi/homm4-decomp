#!/usr/bin/env python3
"""How much of a heroes4.exe that this source was built to is the original, byte for byte.

    compare.py BUILT ORIGINAL [--gog FILE]

ORIGINAL is heroes4.exe of the English Complete 3.0 of GOG. GOG and the copy protection of the disc changed it after the linker had
written it; cmake/post-link-edits.tsv lists these changes, and they are undone first. In the table, what the exact build cuts out of
the original proves nothing and counts as different.

--gog makes the same changes to BUILT and writes the result to FILE: GOG's own heroes4.exe, if the build is identical to what the
linker wrote. If it is not, the changes have no place in it, and nothing is written.

The exit code is 0 if BUILT is what the linker wrote, and FILE the original itself; 1 if not.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

from heroes4 import resources, tsv
from heroes4.pe import Pe
from heroes4.project import ROOT, SECTIONS_CUT_OUT

EDITS = ROOT / "cmake/post-link-edits.tsv"


def edits(before: str, after: str) -> list[tuple[int, bytes, bytes]]:
    """(place, old bytes, new bytes). Place in the file and address in memory are the same here."""
    return [(int(row["rva"], 16), bytes.fromhex(row[before]), bytes.fromhex(row[after])) for row in tsv.read(EDITS)]


def edited(data: bytes, changes: list[tuple[int, bytes, bytes]]) -> tuple[bytes, int]:
    """The file with all changes, and how many of them had no place."""
    result, lost = bytearray(data), 0
    for at, old, new in changes:
        lost += data[at:at + len(old)] != old
        result[at:at + len(old)] = new
    return bytes(result), lost


def as_linked(original: Pe, built: Pe) -> bytes:
    """The original as the linker wrote it. GOG replaced .rsrc; if ours is the linker's, which its checksum shows, it takes its place."""
    data, lost = edited(original.data, edits("retail", "link"))
    if lost:
        raise SystemExit(f"{original.path} is not heroes4.exe of the English Complete 3.0 of GOG")
    section, linked = original.section(".rsrc"), resources.as_linked(original, built)
    if linked is None:
        return data
    return data[:section.raw] + linked.ljust(section.raw_size, b"\0") + data[section.raw + section.raw_size:]


def report(original: Pe, built: Pe) -> bool:
    """Print the table; whether the files are identical."""
    theirs = as_linked(original, built)
    # One number for each byte: 1 where both are equal, 0 where not.
    equal = bytearray(x == y for x, y in zip(theirs, built.data))
    for name, ranges in SECTIONS_CUT_OUT.items():
        raw = original.section(name).raw - original.section(name).rva
        for start, end in ranges:
            equal[start + raw:end + raw] = bytes(end - start)
    first = min(section.raw for section in original.sections if section.raw_size)
    parts = [("headers", 0, first), *((section.name, section.raw, section.raw_size) for section in original.sections),
             ("whole file", 0, len(theirs))]
    print(f"{'':12}{'identical':>12}{'of bytes':>12}")
    for name, start, size in parts:
        same = sum(equal[start:start + size])
        print(f"{name:12}{same:>12,}{size:>12,}{100 * same / size:>10.2f}%")
    cut = sum(end - start for ranges in SECTIONS_CUT_OUT.values() for start, end in ranges)
    if theirs == built.data:
        print(f"The file is identical to what the original linker wrote. {cut:,} bytes of it were taken out of your executable.")
        return True
    print("Each byte is compared with the one at the same place, so one function of another length moves all that follow.")
    return False


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("built", type=Path)
    parser.add_argument("original", type=Path)
    parser.add_argument("--gog", type=Path, metavar="FILE")
    args = parser.parse_args()
    original, built = Pe(args.original), Pe(args.built)
    identical = report(original, built)
    if args.gog:
        args.gog.unlink(missing_ok=True)
        data, lost = edited(built.data, edits("link", "retail"))
        if lost:
            print(f"{args.gog.name} is not written: {lost} of the {len(edits('link', 'retail'))} changes made after the link have no place in this file.")
            return 1
        section = original.section(".rsrc")
        data = data[:section.raw] + original.data[section.raw:]
        args.gog.write_bytes(data)
        identical = identical and data == original.data
        print(f"{args.gog.name} is " + ("identical to" if data == original.data else "not identical to") + f" {args.original}")
    return 0 if identical else 1


if __name__ == "__main__":
    sys.exit(main())
