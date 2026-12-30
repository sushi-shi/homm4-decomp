#!/usr/bin/env python3
"""Fetch the headers that the campaign editor's sources need and that are not ours to publish.

    editor_headers.py --out FOLDER [--from FOLDER]

    stingray/     Objective Toolkit Pro 7.0 and its Foundation Library, by Stingray
    atl/          two headers of Visual C++ 6.0 that MFC reads and that the toolchain does not have

They come with git from public repositories, at the commits that tools/heroes4/project.py names, or from a folder that has them. In
both cases only files with the checksum there are accepted. A folder that has them already is left as it is.
"""
from __future__ import annotations

import argparse
from pathlib import Path

from heroes4 import fetched
from heroes4.project import SPEC


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--out", type=Path, required=True, metavar="FOLDER", help="where to have them")
    parser.add_argument("--from", type=Path, dest="given", metavar="FOLDER", help="a folder that has them")
    arguments = parser.parse_args()
    fetched.stage(SPEC["inputs"]["editor"]["headers"], arguments.out, arguments.given)


if __name__ == "__main__":
    main()
