"""homm4.core.post_link - the executable as LINK wrote it.

    build/orig/heroes4.exe + config/retail/post-link-edits.tsv --> build/gen/link_view.exe

SafeDisc put decoy calls into the padding between functions and a string
routine behind .text, and took the hints out of the import tables; GOG patched
five places in the code and the header, and wrote the resources anew. The view undoes both, except for the contents of
.rsrc. Every later stage reads the view and none the retail file. An edit whose
retail bytes are not in the executable stops the stage.
"""
from __future__ import annotations

import argparse
from collections import Counter

from homm4.core import image, tables, tsv
from homm4.core.project import ROOT

EDITS = ROOT / image.path("config/retail/post-link-edits.tsv")
VIEW = ROOT / image.path("build/gen/link_view.exe")


def main(argv: list[str] | None = None) -> int:
    argparse.ArgumentParser(prog="homm4 link-view", description=__doc__,
                            formatter_class=argparse.RawDescriptionHelpFormatter).parse_args(argv)
    retail = image.pin()
    data, count, changed = bytearray((ROOT / retail["path"]).read_bytes()), Counter(), 0
    for row in tables.rows(EDITS):
        # File offset and RVA are equal in this executable up to .data's end.
        at, size = int(row["rva"], 16), int(row["size"])
        before, after = bytes.fromhex(row["retail"]), bytes.fromhex(row["link"])
        if not len(before) == len(after) == size:
            raise SystemExit(f"{EDITS}: {row['rva']}: the size is not that of the bytes")
        if data[at:at + size] != before:
            raise SystemExit(f"{EDITS}: {row['rva']}: the executable holds {data[at:at + size].hex()}")
        data[at:at + size] = after
        count[row["kind"]] += 1
        changed += size
    tsv.write_if_changed(VIEW, bytes(data))
    print(f"[link-view] undid {changed:,} bytes: " + ", ".join(f"{n} {kind}" for kind, n in count.items()))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
