#!/usr/bin/env python3
"""Compile the Windows resources of Heroes IV with llvm-rc."""

import argparse
import subprocess
import tempfile
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rc", default="llvm-rc")
    parser.add_argument("--sdk", type=Path, required=True)
    parser.add_argument("--pictures", type=Path, required=True, help="The folder of the icon and the cursor")
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.output.parent) as temp:
        result = Path(temp) / "output.res"
        compiler = subprocess.run([
            args.rc, "/C1252", "/I", args.input.parent, "/I", args.pictures,
            "/I", args.sdk / "include", "/FO", result, args.input,
        ])
        if compiler.returncode == 0:
            result.replace(args.output)
        return compiler.returncode


if __name__ == "__main__":
    raise SystemExit(main())
