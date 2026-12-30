"""homm4 defaults - calls that write out what the parameter has as its default.

    homm4 defaults [UNIT...]            each call, with what goes
    homm4 --image editor defaults       calls in the editor's own files
    homm4 defaults --fix [UNIT...]      leaves these arguments out

    open(point, true, k_align_bottom, false)   ->   open(point)

The compiler puts the same values into the call, so its code stays. The first argument of a constructor always stays.
"""
from __future__ import annotations

import argparse
import re
from concurrent.futures import ProcessPoolExecutor

from clang.cindex import CursorKind as K

from homm4.cleanliness import scan
from homm4.core import clang, image
from homm4.core.project import ROOT

WIDTH, TAB = 120, 4


def find(unit: str) -> dict[str, dict[int, tuple[int, int, int]]]:
    """file -> end of a call -> (its start, where the text that goes starts, where it ends)."""
    files = {str(path): path for path in scan.owners()[unit]}
    data = {name: scan.texts()[path].encode("latin-1") for name, path in files.items()}
    found: dict[str, dict] = {}

    def text(cursor) -> str:
        start, end = cursor.extent.start, cursor.extent.end
        same = start.file and end.file and start.file.name == end.file.name and start.file.name in data
        return data[start.file.name][start.offset:end.offset].decode("latin-1") if same else ""

    def walk(cursor) -> None:
        if cursor.kind == K.CALL_EXPR and (last := scan.repeated(cursor, text)):
            name, values = cursor.extent.start.file.name, [text(argument) for argument in last]
            before = [argument for argument in cursor.get_arguments() if argument and text(argument)][:-len(last)]
            end = last[-1].extent.end.offset
            start = before[-1].extent.end.offset if before else last[0].extent.start.offset
            going = data[name][start:end].decode("latin-1")
            if "".join(going.split()) == "".join("".join(("," if before or i else "") + value for i, value in enumerate(values)).split()):
                found.setdefault(name, {})[end] = cursor.extent.start.offset, start, end
        for child in cursor.get_children():
            walk(child)

    source = scan.units()[unit]
    inputs = scan.texts() if image.IS_GAME else scan.dependencies(source)
    for cursor in clang.parse(source, inputs).cursor.get_children():
        if cursor.location.file and cursor.location.file.name in files:
            walk(cursor)
    return found


def columns(line: str) -> int:
    return len(line.expandtabs(TAB))


def without(text: str, calls: dict[int, tuple[int, int, int]]) -> str:
    """The text without these arguments. A call that had two lines gets one if it fits now."""
    for call, start, end in sorted(calls.values(), key=lambda place: -place[2]):
        text = text[:start] + text[end:]
        first, last = text.rfind("\n", 0, call) + 1, text.rfind("\n", 0, start) + 1
        if text.count("\n", call, start) == 1:
            stop = text.find("\n", start)
            head, tail = text[first:last - 1], text[last:stop].lstrip()
            joined = head + (" " if head.endswith(",") else "") + tail
            if re.search(r"[,(]$", head) and "//" not in head and columns(joined) <= WIDTH:
                text = text[:first] + joined + text[stop:]
    return text


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 defaults", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--fix", action="store_true")
    args = parser.parse_args(argv)
    if strangers := set(args.unit) - set(scan.units()):
        raise SystemExit(f"[defaults] no source of {image.KEY}: {', '.join(sorted(strangers))}")
    clang.mirror()
    with ProcessPoolExecutor(scan.JOBS) as pool:
        found = {name: calls for part in pool.map(find, args.unit or sorted(scan.units()), chunksize=4) for name, calls in part.items()}
    for name, calls in sorted(found.items()):
        path = next(path for path in scan.texts() if str(path) == name)
        text = scan.texts()[path]
        if args.fix:
            path.write_text(without(text, calls), "latin-1")
        else:
            for _, start, end in sorted(calls.values()):
                print(f"{path.relative_to(ROOT)}:{text.count(chr(10), 0, start) + 1}  {' '.join(text[start:end].split()).removeprefix(', ')}")
    print(f"[defaults] {sum(map(len, found.values()))} calls in {len(found)} files" + (", now without them" if args.fix else ""))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
