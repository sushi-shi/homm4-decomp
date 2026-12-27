#!/usr/bin/env python3
"""Spell what Visual C++ 6.0 took for granted as standard C++.

    standard_cxx.py convert [PATH...]   rewrite files (default: include/game src/game tests)
    standard_cxx.py check [PATH...]     list the files convert would change

The game's source is merged in from the engine branch, which Visual C++ 6.0 must
still compile. These are the changes that touch many files and that no person has
to think about. Run `convert` after such a merge. Running it again changes nothing.
docs/porting.md, "The game's source", says why each rule is there.

  enum t_x            ->  enum t_x : int          every named enum, declared or defined
  std::_cpp_min/_max  ->  std::min/std::max
  __int64             ->  long long
  stricmp(...)        ->  platform::stricmp(...)  and so strnicmp, memicmp, _vsnprintf, with platform/runtime.h
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

FOLDERS = ("include/game", "src/game", "tests")
SUFFIXES = (".h", ".cpp")

TOKEN = re.compile(r"""
    (?P<directive>^[ \t]*\#(?:\\\r?\n|/\*.*?\*/|//[^\n]*|[^\n])*)
  | (?P<comment>//[^\n]*|/\*.*?\*/)
  | (?P<text>"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*')
  | (?P<number>\.?\d(?:[\w.]|(?<=[eEpP])[+-])*)
  | (?P<word>[A-Za-z_]\w*)
  | (?P<space>\s+)
  | (?P<other>.)
""", re.VERBOSE | re.DOTALL | re.MULTILINE)

WORDS = {"_cpp_min": "min", "_cpp_max": "max"}
# Functions that only the Microsoft runtime has. The platform has them with the same results.
RUNTIME = {"stricmp": "stricmp", "_stricmp": "stricmp", "_strcmpi": "stricmp", "strnicmp": "strnicmp",
           "_strnicmp": "strnicmp", "memicmp": "memicmp", "_memicmp": "memicmp", "_vsnprintf": "vsnprintf"}
RUNTIME_HEADER = '#include "platform/runtime.h"'


def next_code(tokens, index: int) -> int:
    index += 1
    while index < len(tokens) and tokens[index][0] in ("space", "comment"):
        index += 1
    return index


def convert(source: str) -> str:
    tokens = [[match.lastgroup, match.group()] for match in TOKEN.finditer(source)]
    runtime = False
    for index, (kind, value) in enumerate(tokens):
        if kind != "word":
            continue
        if value == "enum":
            # enum t_x;   enum t_x {   but not `enum {`, `enum t_x : int` or `enum t_x value;`
            name = next_code(tokens, index)
            after = next_code(tokens, name)
            if after < len(tokens) and tokens[name][0] == "word" and tokens[after][1] in (";", "{"):
                tokens[name][1] += " : int"
        elif value in WORDS:
            tokens[index][1] = WORDS[value]
        elif value == "__int64":
            tokens[index][1] = "long long"
        elif value in RUNTIME:
            before = index - 1
            while before >= 0 and tokens[before][0] in ("space", "comment"):
                before -= 1
            after = next_code(tokens, index)
            if tokens[before][1] not in (":", ".", ">") and after < len(tokens) and tokens[after][1] == "(":
                tokens[index][1] = "platform::" + RUNTIME[value]
                runtime = True
    result = "".join(value for _, value in tokens)
    if runtime and RUNTIME_HEADER not in result:
        # Behind the last include of the file.
        end = max(match.end() for match in re.finditer(r"^[ \t]*#[ \t]*include[^\n]*\n", result, re.MULTILINE))
        result = result[:end] + RUNTIME_HEADER + "\n" + result[end:]
    return result


def files(paths: list[str]) -> list[Path]:
    found = []
    for path in map(Path, paths or FOLDERS):
        if path.is_dir():
            found += sorted(p for p in path.rglob("*") if p.suffix in SUFFIXES)
        else:
            found.append(path)
    return found


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("command", choices=("convert", "check"))
    parser.add_argument("paths", nargs="*")
    arguments = parser.parse_args()
    changed = 0
    for path in files(arguments.paths):
        # The files are Windows-1252 with CRLF or LF: keep every byte that is not rewritten.
        source = path.read_bytes().decode("latin-1")
        result = convert(source)
        if result == source:
            continue
        changed += 1
        if arguments.command == "check":
            print(path)
        else:
            path.write_bytes(result.encode("latin-1"))
    if arguments.command == "check":
        return 1 if changed else 0
    print(f"{changed} files changed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
