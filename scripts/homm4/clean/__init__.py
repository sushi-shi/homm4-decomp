"""homm4 clean - the source branch: ordinary C++ of the game without the marks of the decompilation, and a build of its own.

    homm4 clean                      write build/clean and say what was left out
    homm4 clean --sentences [RULE]   list the sentences of comments that were left out
    homm4 clean --verify             compile and link build/clean as the exact build, and compare every object and the image with ours
    homm4 clean --usual              compile and link build/clean as the usual build, which has to link and tells LINK nothing
    homm4 clean --without-lines --verify    the same check on a tree without the empty lines of the exact build; it notes which
                                     files need them, and from then on only these get them
    homm4 clean --publish BRANCH     commit build/clean on the local branch; nothing is pushed

docs/tooling/clean-source.md has the rules. The branch is never edited by hand: what is wrong there is put right here.
"""
from __future__ import annotations

import argparse

from homm4.clean import publish, source, verify


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 clean", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--sentences", nargs="?", const="", metavar="RULE")
    parser.add_argument("--verify", action="store_true")
    parser.add_argument("--usual", action="store_true")
    parser.add_argument("--without-lines", action="store_true")
    parser.add_argument("--publish", metavar="BRANCH")
    args = parser.parse_args(argv)
    if args.publish:
        publish.check(args.publish)
    if args.without_lines and (args.publish or not args.verify):
        raise SystemExit("[clean] --without-lines measures, with --verify: it writes a tree without the empty lines, compares its "
                         "objects and notes the files that need lines")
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
