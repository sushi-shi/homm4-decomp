"""homm4 - the commands of the matching decompilation of Heroes of Might and Magic IV.

One table gives the commands, their modules and what they write. Every module
has its own `--help`.
"""
from __future__ import annotations

import importlib
import sys

VERBS = (
    # name             module                      help                                              writes
    ("init",           "init.toolchain",           "stage the executable, make the Wine prefix",     "build/"),
    ("build",          "build.build",              "compile, compare and print scores",              "build/"),
    ("sema",           "sema",                     "read and compare functions: diff, disasm, ...",  "build/"),
    ("inlines",        "sema.inlines",             "the database for `homm4 sema inlines`",           "build/; --write: config/"),
    ("status",         "match.status",             "scores; `update` banks them",                    "build/; update: config/, docs/"),
    ("configure",      "build.configure",          "write build.ninja from config/units.toml",       "build.ninja"),
    ("link",           "build.link",               "link our objects as the original was linked",    "build/link/"),
    ("link-diff",      "build.link_diff",          "our image against the original",                 "-"),
    ("link-view",      "core.post_link",           "undo the edits made after linking",              "build/gen/"),
    ("delink",         "delink.targets",           "cut the executable into one object per unit",    "build/objdiff/raw/"),
    ("cc",             "compile.cc",               "compile one unit",                               "build/objdiff/base/"),
    ("claims",         "compile.claims",           "which compiled function claims which address",    "build/gen/claims/"),
    ("model",          "model",                    "join the source's claims and the imported names", "build/gen/"),
    ("normalize",      "compare.normalize",        "give both objects of a unit the same names",      "build/objdiff/"),
    ("order",          "compare.order",            "the functions of our objects in their order",    "-"),
    ("data",           "compare.data",             "contents and order of our data",                 "-"),
    ("debug-map",      "build.debug_map",          "the map of our debug build against that of 2002", "-"),
    ("second-target",  "sema.second_target",       "our source with the compiler of the Chinese 3.0", "build/second-target/"),
    ("mac",            "mac",                      "helpers that the Mac program still calls",       "build/mac/; pairs --write: config/"),
    ("report",         "compare.report",           "score one unit with objdiff",                    "build/objdiff/report/"),
    ("census",         "census.run",               "function bounds and relocations",                "--write: config/retail/"),
    ("link-order",     "census.link_order",        "which unit owns which addresses",                "--write: config/retail/"),
    ("import-symbols", "census.import_symbols",    "names from homm4-symbols at a commit",           "config/symbols/"),
    ("claim-comments", "compile.claim_comments",   "order of comment, claims and definition",        "--fix: src/, include/"),
    ("debt",           "cleanliness.debt",         "what a reconstruction leaves in the source",     "build/debt/"),
    ("parity",         "parity",                   "the game's readers against those in Rust",       "build/parity/"),
    ("vc6",            "vc6",                      "look into the compiler: places, il, cb, ...",     "build/vc6/"),
    ("worktree",       "worktree",                 "make or remove a checkout for one line of work", "another checkout"),
)


def usage() -> str:
    lines = [__doc__.strip(), "", "usage: homm4 COMMAND [ARGUMENTS]", ""]
    for name, _, text, writes in VERBS:
        lines.append(f"  {name:<16}{text:<52}{writes}")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if not argv or argv[0] in ("-h", "--help", "help"):
        print(usage())
        return 0
    module = next((module for name, module, _, _ in VERBS if name == argv[0]), None)
    if module is None:
        print(f"homm4: no command {argv[0]!r}; `homm4 --help` lists them", file=sys.stderr)
        return 2
    try:
        return importlib.import_module(f"homm4.{module}").main(argv[1:])
    except FileNotFoundError as error:
        raise SystemExit(f"homm4 {argv[0]}: {error.filename} is missing. `homm4 build` makes what lies in build/.")
