#!/usr/bin/env python3
"""Spell what Visual C++ 6.0 took for granted as standard C++.

    standard_cxx.py convert [PATH...]   rewrite files (default: include/game src/game tests)
    standard_cxx.py check [PATH...]     list the files convert would change
    standard_cxx.py merge REF           merge a branch that Visual C++ 6.0 still compiles

The game's source is merged in from the engine branch, which Visual C++ 6.0 must
still compile. These are the changes that touch many files and that no person has
to think about. Running convert again changes nothing. docs/porting.md, "The
game's source", says why each rule is there.

  enum t_x                 ->  enum t_x : i32      every named enum, declared or defined
  std::_cpp_min, _cpp_max  ->  std::min, std::max
  std::_BADOFF             ->  std::streamoff(-1)
  stricmp(...)             ->  platform::stricmp(...), and so strnicmp, memicmp, _vsnprintf,
                               with platform/runtime.h
  std::auto_ptr<t_x>       ->  std::unique_ptr<t_x>, and std::auto_ptr<t_x>(NULL) or (0) -> std::unique_ptr<t_x>()

Then it names the integers by size (int -> i32, unsigned long -> u32 ...) with the engine's
tools/fixed_ints.py, so that a file is converted in the same way on both branches.
Preprocessor lines, comments and texts stay as they are.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fixed_ints  # noqa: E402

FOLDERS = fixed_ints.FOLDERS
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

WORDS = {"_cpp_min": "min", "_cpp_max": "max", "_BADOFF": "streamoff(-1)"}
# Functions that only the Microsoft runtime has. The platform has them with the same results.
RUNTIME = {"stricmp": "stricmp", "_stricmp": "stricmp", "_strcmpi": "stricmp", "strnicmp": "strnicmp",
           "_strnicmp": "strnicmp", "memicmp": "memicmp", "_memicmp": "memicmp", "_vsnprintf": "vsnprintf"}
RUNTIME_HEADER = '#include "platform/runtime.h"'


def is_gap(token) -> bool:
    return token[0] in ("space", "comment")


def next_code(tokens, index: int) -> int:
    index += 1
    while index < len(tokens) and is_gap(tokens[index]):
        index += 1
    return index


def previous_code(tokens, index: int) -> int:
    index -= 1
    while index >= 0 and is_gap(tokens[index]):
        index -= 1
    return index


def null_arguments(tokens) -> set[int]:
    """The NULL or 0 of every std::auto_ptr<...>(NULL). In std::unique_ptr<...>(NULL) it could mean a pointer or nullptr."""
    found = set()
    for index, (kind, value) in enumerate(tokens):
        if value != "auto_ptr":
            continue
        position = next_code(tokens, index)
        if position >= len(tokens) or tokens[position][1] != "<":
            continue
        depth = 0
        while position < len(tokens):
            depth += {"<": 1, ">": -1}.get(tokens[position][1], 0)
            if depth == 0 or tokens[position][1] in (";", "{", "}"):
                break
            position += 1
        first = next_code(tokens, position)
        second = next_code(tokens, first)
        third = next_code(tokens, second)
        if third < len(tokens) and tokens[first][1] == "(" and tokens[second][1] in ("NULL", "0") and tokens[third][1] == ")":
            found.add(second)
    return found


def rename(tokens) -> tuple[list[tuple[str, str, str]], bool]:
    """Each token as (kind, old text, new text), and whether the file now calls the platform's runtime."""
    result = []
    runtime = False
    nulls = null_arguments(tokens)
    index = 0
    while index < len(tokens):
        kind, value = tokens[index]
        end = index + 1
        new = value
        if index in nulls:
            new = ""
        elif kind == "word":
            if value == "enum":
                # enum t_x;   enum t_x {   but not `enum {`, `enum t_x : int` or `enum t_x value;`
                name = next_code(tokens, index)
                after = next_code(tokens, name)
                if after < len(tokens) and tokens[name][0] == "word" and tokens[after][1] in (";", "{"):
                    end = name + 1
                    value = "".join(text for _, text in tokens[index:end])
                    new = value + " : int"
            elif value in WORDS:
                new = WORDS[value]
            elif value == "auto_ptr" and [tokens[i][1] for i in range(max(0, index - 3), index)] == ["std", ":", ":"]:
                new = "unique_ptr"
            elif value in RUNTIME:
                before = previous_code(tokens, index)
                after = next_code(tokens, index)
                if (before < 0 or tokens[before][1] not in (":", ".", ">")) \
                        and after < len(tokens) and tokens[after][1] == "(":
                    new = "platform::" + RUNTIME[value]
                    runtime = True
        result.append((kind, value, new))
        index = end
    return result, runtime


def column(before: int, text: str) -> int:
    """The column after text that starts at column `before`."""
    line = text.rfind("\n")
    return before + len(text) if line < 0 else len(text) - line - 1


def convert(source: str) -> str:
    """The text of one file after the rules of this script.

    Lines that were aligned with the parenthesis above stay so, and a comment behind the code keeps its column.
    """
    parts, runtime = rename([(match.lastgroup, match.group()) for match in TOKEN.finditer(source)])
    result = []
    opened = []  # The old and new column behind each open parenthesis.
    old = new = 0
    for index, (kind, before, after) in enumerate(parts):
        if kind == "space":
            if "\n" in before:
                start, indent = before[:before.rfind("\n") + 1], before[before.rfind("\n") + 1:]
                if opened and len(indent) == opened[-1][0]:
                    tabs = len(indent) - len(indent.lstrip("\t"))
                    after = start + "\t" * tabs + " " * (opened[-1][1] - tabs)
            elif old > new and len(before) > 1:
                after = before + " " * (old - new)
            elif old < new and len(before) > new - old and index + 1 < len(parts) and parts[index + 1][0] == "comment":
                after = before[:len(before) - (new - old)]
        old, new = column(old, before), column(new, after)
        if before == "(":
            opened.append((old, new))
        elif before == ")" and opened:
            opened.pop()
        result.append(after)
    converted = "".join(result)
    if runtime and RUNTIME_HEADER not in converted:
        # Behind the last include of the file.
        end = max(match.end() for match in re.finditer(r"^[ \t]*#[ \t]*include[^\n]*\n", converted, re.MULTILINE))
        converted = converted[:end] + RUNTIME_HEADER + "\n" + converted[end:]
    return converted


def convert_bytes(path: str, data: bytes) -> bytes:
    if Path(path).name in fixed_ints.SKIPPED:
        return data
    # The files are Windows-1252: keep every byte that is not rewritten. The enums get `: int` here and the
    # integers their names there, so an enum ends as `enum t_x : i32`.
    return fixed_ints.convert_bytes(path, convert(data.decode("latin-1")).encode("latin-1"))


def files(paths: list[str]) -> list[Path]:
    found = []
    for path in map(Path, paths):
        if path.is_dir():
            found += sorted(p for p in path.rglob("*") if p.suffix in SUFFIXES and p.is_file())
        elif path.is_file():
            found.append(path)
        else:
            raise SystemExit(f"standard_cxx: no such file or folder: {path}")
    return found


def rewrite(paths: list[str], write: bool) -> int:
    changed = 0
    for path in files(paths):
        before = path.read_bytes()
        after = convert_bytes(str(path), before)
        if after != before:
            changed += 1
            if write:
                path.write_bytes(after)
            else:
                print(path)
    print(f"standard_cxx: {changed} file(s) {'changed' if write else 'to change'}", file=sys.stderr)
    return changed


def git(*arguments: str, data: bytes | None = None, index: str | None = None) -> str:
    environment = dict(os.environ)
    if index:
        environment["GIT_INDEX_FILE"] = index
    run = subprocess.run(["git", *arguments], input=data, env=environment, stdout=subprocess.PIPE, check=True)
    return run.stdout.decode().strip()


def converted_commit(commit: str, *parents: str, skipped: frozenset[str] = frozenset()) -> str:
    """A loose commit that holds the tree of `commit` after convert, but for the skipped files."""
    with tempfile.TemporaryDirectory() as folder:
        index = os.path.join(folder, "index")
        git("read-tree", commit, index=index)
        updates = []
        listing = git("ls-files", "--stage", "--", *(f"{name}/" for name in FOLDERS), index=index)
        for line in listing.splitlines():
            entry, path = line.split("\t", 1)
            mode, blob, _ = entry.split()
            if not path.endswith(SUFFIXES) or path in skipped:
                continue
            before = subprocess.run(["git", "cat-file", "blob", blob], stdout=subprocess.PIPE, check=True).stdout
            after = convert_bytes(path, before)
            if after != before:
                blob = git("hash-object", "-w", "--stdin", data=after)
                updates.append(f"{mode} {blob}\t{path}\n")
        git("update-index", "--index-info", data="".join(updates).encode(), index=index)
        tree = git("write-tree", index=index)
    options = [word for parent in parents for word in ("-p", parent)]
    return git("commit-tree", tree, *options, "-m", f"{commit[:9]} as standard C++")


def merge(ref: str) -> int:
    """Three-way merge with every side converted, so that only the real changes meet.

        base  --convert-->  base'  ---\\
        ours                ours   ----+-- merge --> the working tree
        ref   --convert-->  ref'   ---/

    The commit still records `ref` itself as its second parent.
    """
    if git("status", "--porcelain", "--untracked-files=no"):
        raise SystemExit("standard_cxx: commit or remove your changes first")
    theirs = git("rev-parse", "--verify", ref + "^{commit}")
    base = git("merge-base", "HEAD", theirs)
    if base == theirs:
        print(f"standard_cxx: {ref} is merged already")
        return 0
    # A file that this branch has not converted yet is merged as it is on every side.
    left = frozenset(git("diff", "--name-only", "HEAD", converted_commit("HEAD")).splitlines())
    if left:
        print(f"standard_cxx: {len(left)} file(s) of this branch are not converted and merge as they are",
              file=sys.stderr)
    old = converted_commit(base, skipped=left)
    new = converted_commit(theirs, old, skipped=left)
    # Record the merge without its changes, then apply them from the copies.
    git("merge", "--no-commit", "--no-ff", "-s", "ours", theirs)
    result = subprocess.run(["git", "merge-recursive", old, "--", "HEAD", new]).returncode
    if result > 1:
        raise SystemExit("standard_cxx: git merge-recursive failed; `git merge --abort` goes back")
    # What this branch does not have comes back as a conflict where the other side changed it.
    subprocess.run(["sh", "tools/after_merge.sh"], check=True)
    if result and not git("diff", "--name-only", "--diff-filter=U"):
        result = 0
    if result:
        print("standard_cxx: resolve the conflicts, `git add` the files, then `git commit`")
    else:
        print("standard_cxx: merged without conflicts; build it, then `git commit`")
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=("convert", "check", "merge"))
    parser.add_argument("argument", nargs="*")
    options = parser.parse_args()
    if options.command == "merge":
        if len(options.argument) != 1:
            parser.error("merge needs one branch or commit")
        return merge(options.argument[0])
    paths = options.argument or [name for name in FOLDERS if Path(name).is_dir()]
    changed = rewrite(paths, options.command == "convert")
    return 1 if changed and options.command == "check" else 0


if __name__ == "__main__":
    sys.exit(main())
