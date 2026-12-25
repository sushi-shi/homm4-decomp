"""homm4 evidence - what we have about a function, in one command.

    homm4 evidence TARGET... [--only SECTION,...] [--skip SECTION,...] [--out DIR] [--no-build]

For each target this runs the commands that one would call one after the other, in this order:

    section        group      command                                         what it shows
    score          sema       homm4 status functions --va TARGET              CUR and MAX
    summary        sema       homm4 sema diff TARGET --summary                every view's verdict; builds the unit first
    structure      sema       homm4 sema diff TARGET --structure              blocks of ours beside the executable's
    source         sema       homm4 sema diff TARGET --source                 the same under our source lines
    retail         sema       homm4 sema read TARGET                          the executable's code in short form
    predict-inline vc6        homm4 vc6 predict-inline TARGET                 what the compiler copies, and at what price
    shape          2002       homm4 sema shape TARGET --verbose               size and calls in the debug build of 2002
    inlines        2002       homm4 sema inlines TARGET                       the reading note, and helpers that may be written out
    chinese        chinese    homm4 sema diff TARGET --second-target --summary    ours by the older compiler, against that program
    mac-calls      mac        homm4 mac calls TARGET                          the calls of the Mac function beside ours

A TARGET is what `homm4 sema diff` takes: an address, a decorated name, or `name` and `class::name` when one function has it. --only and
--skip take sections and groups; both repeat and accept lists with commas. A section whose program is not staged says so and counts as
skipped. --out writes each section to DIR/TARGET.SECTION.txt and prints an index. --no-build compares the last built objects.

Exit status: 0 when every section that ran answered 0, 1 when one found a difference, 2 when one failed.
"""
from __future__ import annotations

import argparse
import contextlib
import importlib
import os
import sys
import time
import traceback
from collections.abc import Iterator
from pathlib import Path
from typing import NamedTuple

from homm4.census import second_program
from homm4.mac import program as mac_program
from homm4.sema.function import Index


class Section(NamedTuple):
    name: str
    group: str
    module: str
    command: str        # `{}` stands for the address


SECTIONS = (
    Section("score", "sema", "match.status", "status functions --va {}"),
    Section("summary", "sema", "sema", "sema diff {} --summary"),
    Section("structure", "sema", "sema", "sema diff {} --structure"),
    Section("source", "sema", "sema", "sema diff {} --source"),
    Section("retail", "sema", "sema", "sema read {}"),
    Section("predict-inline", "vc6", "vc6", "vc6 predict-inline {}"),
    Section("shape", "2002", "sema", "sema shape {} --verbose"),
    Section("inlines", "2002", "sema", "sema inlines {}"),
    Section("chinese", "chinese", "sema", "sema diff {} --second-target --summary"),
    Section("mac-calls", "mac", "mac", "mac calls {}"),
)
#: Programs that a checkout can do without: the group that needs one, and the option of `homm4 init` that stages it.
OPTIONAL = {"chinese": (second_program.PROGRAM, "--cht-exe"), "mac": (mac_program.PATH, "--mac-pef")}


def chosen(only: list[str], skip: list[str]) -> list[Section]:
    def named(values: list[str]) -> set[str]:
        found = set()
        for name in ",".join(values).split(","):
            if name and not (own := {one.name for one in SECTIONS if name in (one.name, one.group)}):
                known = sorted({one.name for one in SECTIONS} | {one.group for one in SECTIONS})
                raise SystemExit(f"[evidence] no section {name}; there are {', '.join(known)}")
            found |= own if name else set()
        return found
    wanted, unwanted = named(only), named(skip)
    return [one for one in SECTIONS if (not wanted or one.name in wanted) and one.name not in unwanted]


@contextlib.contextmanager
def written_to(path: Path) -> Iterator[None]:
    """Everything that is printed goes to the file, that of child processes too."""
    sys.stdout.flush()
    sys.stderr.flush()
    kept = os.dup(1), os.dup(2)
    with path.open("wb") as file:
        os.dup2(file.fileno(), 1)
        os.dup2(file.fileno(), 2)
        try:
            yield
        finally:
            sys.stdout.flush()
            sys.stderr.flush()
            for number, descriptor in enumerate(kept, 1):
                os.dup2(descriptor, number)
                os.close(descriptor)


def run(section: Section, words: list[str]) -> int:
    """0 answered, 1 a difference, 2 failed. A message instead of a number is a failure, as in a shell."""
    try:
        return importlib.import_module(f"homm4.{section.module}").main(words[1:]) or 0
    except SystemExit as end:
        if isinstance(end.code, str):
            print(end.code)
        return end.code if isinstance(end.code, int) else 0 if end.code is None else 2
    except BrokenPipeError:
        raise
    except Exception:
        traceback.print_exc()
        return 2


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 evidence", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("target", nargs="+")
    parser.add_argument("--only", action="append", default=[], metavar="SECTION,...")
    parser.add_argument("--skip", action="append", default=[], metavar="SECTION,...")
    parser.add_argument("--out", type=Path, metavar="DIR")
    parser.add_argument("--no-build", action="store_true")
    args = parser.parse_args(argv)
    sections, index, worst = chosen(args.only, args.skip), Index(), 0
    if args.out:
        args.out.mkdir(parents=True, exist_ok=True)
    for target in args.target:
        rva = index.rva(target)
        address = f"{rva + index.image.base:#010x}"
        print(f"=== {address} {index.title(rva)}")
        for section in sections:
            program, option = OPTIONAL.get(section.group, (None, ""))
            if program and not program.is_file():
                print(f"--- {section.name}: skipped, `homm4 init {option} FILE` stages its program")
                continue
            words = section.command.format(address).split()
            if args.no_build and words[:2] == ["sema", "diff"]:
                words.append("--no-build")
            start = time.monotonic()
            if args.out:
                path = args.out / f"{address}.{section.name}.txt"
                with written_to(path):
                    code = run(section, words)
                print(f"--- {section.name:<14} rc {code}  {time.monotonic() - start:5.1f} s  {path}")
            else:
                print(f"--- {section.name}: homm4 {' '.join(words)}", flush=True)
                code = run(section, words)
                sys.stdout.flush()
            worst = max(worst, code)
    return worst


if __name__ == "__main__":
    raise SystemExit(main())
