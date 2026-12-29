"""homm4 clean - the source branch: ordinary C++ of the game without the marks of the decompilation, and a build of its own.

    homm4 clean                      write build/clean and say what was left out
    homm4 clean --sentences [RULE]   list the sentences of comments that were left out
    homm4 clean --verify             compile and link build/clean as the exact build, and compare every object and the image with ours
    homm4 clean --usual              compile and link build/clean as the usual build, which has to link and tells LINK nothing
    homm4 clean --without-lines --verify    the same check on a tree without the empty lines of the exact build; it notes which
                                     files need them, and from then on only these get them
    homm4 clean --publish BRANCH     commit build/clean on the local branch; nothing is pushed
    homm4 --image editor clean --verify, --usual, --without-lines --verify      the same checks for the campaign editor. The tree is one
                                     for both programs, and `homm4 clean` needs the editor's objects: `homm4 --image editor build`

docs/tooling/clean-source.md has the rules. The branch is never edited by hand: what is wrong there is put right here.
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys

from homm4.clean import publish, source, verify
from homm4.core import image


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 clean", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--sentences", nargs="?", const="", metavar="RULE")
    parser.add_argument("--verify", action="store_true")
    parser.add_argument("--usual", action="store_true")
    parser.add_argument("--without-lines", action="store_true")
    parser.add_argument("--publish", metavar="BRANCH")
    parser.add_argument("--write-only", action="store_true", help=argparse.SUPPRESS)        # with --without-lines, for `second`
    args = parser.parse_args(argv)
    if args.without_lines and (args.publish or not (args.verify or args.write_only)):
        raise SystemExit("[clean] --without-lines measures, with --verify: it writes a tree without the empty lines, compares its "
                         "objects and notes the files that need lines")
    if not image.IS_GAME:
        return second(args)
    if args.publish:
        publish.check(args.publish)
    count = source.generate(not args.without_lines)
    if args.sentences is not None:
        for rule, place, sentence in count.sentences:
            if args.sentences in ("", rule):
                print(f"{place}: [{rule}] {sentence}")
    print(f"[clean] {source.OUT.relative_to(source.ROOT)}: {count.files} files of code, {count.lines['before']:,} lines are now "
          f"{count.lines['after']:,}; {count.lines['claims']:,} claims left out")
    print("[clean] comments: " + ", ".join(f"{number:,} {what}" for what, number in count.comments.most_common()))
    print("[clean] left out: " + ", ".join(f"{number:,} {rule}" for rule, number in count.rules.most_common()))
    if args.verify or args.usual:
        return (verify.run(count.moved if args.without_lines else None) if args.verify else 0) or (verify.usual() if args.usual else 0)
    if args.publish:
        publish.publish(args.publish)
    return 0


def second(args: argparse.Namespace) -> int:
    """The checks of the campaign editor. A process of the game writes the tree, since that is made of the game's tables, too."""
    if args.publish or args.sentences is not None or not (args.verify or args.usual):
        raise SystemExit("[clean] the tree is one for both programs, so `homm4 clean` writes it; here there are --verify and --usual")
    command = [sys.executable, "-m", "homm4", "clean", *(["--without-lines"] if args.without_lines else []), "--write-only"]
    if subprocess.run(command, env={**os.environ, image.ENV: image.GAME}, check=False).returncode:
        return 1
    measured = {rows[0][0] for _, _, rows in source.files(source.Count()) if rows} if args.without_lines else None
    return (verify.run(measured) if args.verify else 0) or (verify.usual() if args.usual else 0)
