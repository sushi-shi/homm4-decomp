"""homm4 - the commands of the matching decompilation of Heroes of Might and Magic IV.

One table gives the commands, their modules and what they write (the last
column). Every module has its own `--help`.
"""
from __future__ import annotations

import importlib
import os
import sys

from homm4.core import image

GROUPS = (
    # name             module                      help                                              writes
    ("Setup", (
        ("init",           "init.toolchain",           "one-time local setup: executables, toolchain",    "build/"),
        ("configure",      "build.configure",          "regenerate build.ninja from config/units.toml",   "build.ninja"),
        ("worktree",       "worktree",                 "create or remove a linked worktree",              "another checkout"),
    )),
    ("Matching", (
        ("build",          "build.build",              "all images, or --fast UNIT of the selected one",  "build/"),
        ("evidence",       "evidence",                 "everything we have about a function, in one pass", "build/"),
        ("sema",           "sema",                     "read-only navigation: diff, disasm, xref, ...",   "build/"),
        ("vc6",            "vc6",                      "compiler model: predict-inline, states, cb, ...", "build/vc6/"),
        ("status",         "match.status",             "scoreboard and ledger; `update` banks them",      "build/; update: config/, docs/"),
        ("second-target",  "sema.second_target",       "our source with the compiler of the Chinese 3.0", "build/second-target/"),
        ("debug-map",      "build.debug_map",          "the map of our debug build against that of 2002", "-"),
        ("mac",            "mac",                      "helpers that the Mac program still calls",        "build/mac/; pairs --write: config/"),
    )),
    ("Source review", (
        ("inlines",        "sema.inlines",             "the database for `homm4 sema inlines`",           "build/; --write: config/"),
        ("debt",           "sema.debt",                "reconstruction debt, one row for each kind",      "build/shared/; --write-readme: docs/"),
        ("name-review",    "cleanliness.names",        "names that are ours and not the original's",      "build/shared/; --write: config/, docs/"),
        ("enums",          "cleanliness.enums",        "every enumeration; names and numbers by value",   "build/; --write: config/reviews/"),
        ("name-guess",     "cleanliness.name_guess",   "names that fit a variable's place in .bss",       "-"),
        ("defaults",       "cleanliness.defaults",     "calls that write out a default argument",         "--fix: src/, include/"),
        ("null-constants", "cleanliness.null_constants", "spell pointer zeros NULL, by target type",     "--fix: src/, include/"),
        ("claim-comments", "compile.claim_comments",   "order of comment, claims and definition",         "--fix: src/, include/"),
        ("order",          "compare.order",            "definition order against the executable",         "-"),
        ("data",           "compare.data",             "contents and order of our data",                  "-"),
        ("sizes",          "compare.sizes",            "sizes of classes that the executable proves",     "--write: config/; --mark: include/"),
    )),
    ("Link", (
        ("link",           "build.link",               "link our objects as the original was linked",     "build/link/"),
        ("names-in-front", "build.names_in_front",     "what the compiler is told of the names in front",  "--write: config/exact/"),
        ("link-diff",      "build.link_diff",          "our image against the original",                  "-"),
        ("projects",       "build.projects",           "the game as a workspace of Visual C++ 6",         "--write: src/"),
        ("link-view",      "core.post_link",           "undo the edits made after linking",               "build/gen/"),
        ("clean",          "clean",                    "the source branch: ordinary C++ with its build",  "build/clean/; --publish: a branch"),
        ("ripple",         "ripple",                   "carry a change outward through the branches",     "build/ripple/; the branches"),
    )),
    ("Steps of a build", (
        ("cc",             "compile.cc",               "compile one unit",                                "build/objdiff/base/"),
        ("claims",         "compile.claims",           "source macros -> claims of one unit",             "build/gen/claims/"),
        ("placements",     "compile.placements",       "--image KEY: where our objects stand in an image", "--write: config/retail/KEY/"),
        ("model",          "model",                    "the one label join of claims and imported names", "build/gen/"),
        ("delink",         "delink.targets",           "cut the executable into one object per unit",     "build/objdiff/raw/"),
        ("normalize",      "compare.normalize",        "give both objects of a unit the same names",      "build/objdiff/"),
        ("report",         "compare.report",           "score one unit with objdiff",                     "build/objdiff/report/"),
    )),
    ("Tables and files of the game", (
        ("census",         "census.run",               "function bounds and relocations",                 "--write: config/retail/"),
        ("link-order",     "census.link_order",        "which unit owns which addresses",                 "--write: config/retail/"),
        ("library-objects", "census.library_objects",  "the libraries' objects behind the own code",      "--write: config/retail/"),
        ("import-symbols", "census.import_symbols",    "names from homm4-symbols at a commit",            "config/symbols/"),
        ("parity",         "parity",                   "the game's readers against those in Rust",        "build/parity/"),
        ("map-scripts",    "map_scripts",              "what the events and quests of the game's maps do", "--write: map-scripts/"),
    )),
)
MODULES = {name: module for _, verbs in GROUPS for name, module, _, _ in verbs}
#: The commands that work on any image (homm4.core.image). The others read tables that only the game has.
IMAGES = {"init", "configure", "build", "status", "cc", "claims", "model", "delink", "normalize", "report", "census", "link-view", "link", "link-diff",
          "placements", "library-objects", "sema", "vc6", "debt", "name-review", "enums", "names-in-front", "null-constants", "defaults", "claim-comments", "clean"}
#: An option that is a module of its own, because it needs layers behind that of its command.
OPTIONS = {("order", "--states"): "vc6.order_states"}
#: What homm3-decomp calls the same thing.
ALIASES = {("labels",): ["claims"], ("verify", "link-diff"): ["link-diff"]}


def usage() -> str:
    lines = [__doc__.strip(), "", "usage: homm4 [--image KEY] COMMAND [ARGUMENTS]        KEY: " + ", ".join(image.pins())]
    for title, verbs in GROUPS:
        lines += ["", f"{title}:"] + [f"  {name:<16}{text:<52}{writes}" for name, _, text, writes in verbs]
    also = ", ".join(f"`{' '.join(theirs)}` = `{' '.join(ours)}`" for theirs, ours in ALIASES.items())
    return "\n".join([*lines, "", f"Names of homm3-decomp for the same: {also}."])


def main(argv: list[str] | None = None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    argv = image.select(argv)
    if not argv or argv[0] in ("-h", "--help", "help"):
        print(usage())
        return 0
    for theirs, ours in ALIASES.items():
        if tuple(argv[:len(theirs)]) == theirs:
            argv = ours + argv[len(theirs):]
    module = MODULES.get(argv[0])
    for (command, option), other in OPTIONS.items():
        if argv[0] == command and option in argv:
            module = other
            argv = [argument for argument in argv if argument != option]
    if module is None:
        print(f"homm4: no command {argv[0]!r}; `homm4 --help` lists them", file=sys.stderr)
        return 2
    if not image.IS_GAME and argv[0] not in IMAGES:
        print(f"homm4: `{argv[0]}` knows the game alone; with --image {image.KEY} there are: {', '.join(sorted(IMAGES))}", file=sys.stderr)
        return 2
    try:
        return importlib.import_module(f"homm4.{module}").main(argv[1:])
    except BrokenPipeError:             # `homm4 ... | head` has read enough
        os.dup2(os.open(os.devnull, os.O_WRONLY), sys.stdout.fileno())
        return 141
    except FileNotFoundError as error:
        raise SystemExit(f"homm4 {argv[0]}: {error.filename} is missing. `homm4 build` makes what lies in build/.")
