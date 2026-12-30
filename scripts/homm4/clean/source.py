"""homm4.clean.source - the tree of the source branch, made from this checkout.

    src/ include/ vendor/  --comments, claims, blank lines-->  build/clean/{src,include,vendor}
    map-scripts/           --------- as it is ----------->     build/clean/map-scripts
    project/               --------- as they are ---------->   build/clean/{README.md, flake.nix, CMakeLists.txt, cmake/, tools/, docs/}
    the tables of the build  --build_files-->                  build/clean/{src/CMakeLists.txt, src/game/heroes4.dsp, cmake/*.tsv, ...}
    those of the campaign editor  --editor-->                  build/clean/{src/campaign_editor/CMakeLists.txt, cmake/campaign_editor/*}
    docs/                  --------- guide -------------->     build/clean/docs/

A file loses its claims (`VA`, `DATA_AT`), the include of va.h and the comments about the work (homm4.clean.comments). No other line of code
changes: `#line` stays, because the numbers behind it stand in the program.
"""
from __future__ import annotations

import os
import re
import subprocess
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path
from urllib.parse import unquote

from homm4.clean import build_files, comments, editor, exact_lines, guide
from homm4.cleanliness import levers
from homm4.core import tsv
from homm4.core.project import ROOT
from homm4.match import ledger, link_state, page

OUT = ROOT / "build/clean"
PROJECT = Path(__file__).parent / "project"
#: The folders that go over, and what in them does not.
FOLDERS = ("src", "include", "vendor", "map-scripts")
LEFT_OUT = {"include/game/va.h", "src/heroes4.dsw", "src/game/heroes4.dsp", "vendor/README.md", "vendor/smartheap-6.01/README.md"}
#: What only the campaign editor is made of.
EDITOR = (f"src/{editor.NAME}/", f"include/{editor.NAME}/", "vendor/objective-toolkit/", "vendor/htmlhelp/")
#: What of vendor/ is our source and has claims and comments about the work. All else there is a maker's file.
RECONSTRUCTED = ("vendor/smartheap-6.01/", "vendor/miles-6.1c/cleanup.c", "vendor/objective-toolkit/", "vendor/htmlhelp/")
CODE = (".cpp", ".c", ".h", ".rc")
#: A link into another branch. The branch as a whole may be linked.
OTHER_BRANCH = re.compile(r"/homm4-decomp/(?:tree|blob|raw)/[^/]+/.")
#: Nothing of it may be left in the text of a file.
RESIDUE = re.compile(r"\b(?:VA|DATA_AT|SIZE)\(|\bva\.h\b|\bEvidence\b|\bhomm4 |(?<!complete-[34]\.0/)\bdocs/|FLAGGED|\bDead in retail\b|\b0x00[4-9a]\w{5}\b"
                     r"|/home/|/tmp/|\b[Tt]he debug (?:build|map)\b|\btuples?\b")


@dataclass
class Count:
    """What the comments and the claims came to."""
    files: int = 0
    comments: Counter[str] = field(default_factory=Counter)         # kept, reworded, dropped
    rules: Counter[str] = field(default_factory=Counter)            # rule -> sentences and paragraphs that went
    lines: Counter[str] = field(default_factory=Counter)            # before, after, claims
    sentences: list[tuple[str, str, str]] = field(default_factory=list)     # (rule, place, sentence)
    moved: set[str] = field(default_factory=set)                    # the files that have a line behind 127 or read va.h


def tracked(*folders: str) -> list[str]:
    """Git's files: nothing else that lies in the checkout may get out."""
    listed = subprocess.run(["git", "ls-files", "-z", "--", *folders], cwd=ROOT, check=True, capture_output=True, text=True).stdout
    return [name for name in listed.split("\0") if name]


def code(name: str, text: str, count: Count) -> str:
    """A source file for a reader who does not know the executable."""
    gone: set[int] = set()              # the numbers of lines that go away whole
    pieces, last = [], 0
    for comment in comments.comments(text):
        verdict = comments.judge(comment)
        count.comments["kept" if not verdict.changed else "reworded" if verdict.lines else "dropped"] += 1
        for rule, sentence in verdict.dropped:
            count.rules[rule] += 1
            count.sentences.append((rule, f"{name}:{comment.line}", sentence))
        if not verdict.changed:
            continue
        new = comments.rewritten(comment, verdict) if verdict.lines else ""
        # A line of a comment that went keeps a mark until the empty lines round it are looked at.
        pieces += [text[last:comment.start], new or ("" if comment.kind == "behind" else "\x00")]
        last = comment.end
    lines = []
    for line in "".join([*pieces, text[last:]]).split("\n"):
        if "\x00" in line and not line.replace("\x00", "").strip():
            gone.add(len(lines))
        elif exact_lines.VA_H.fullmatch(line):
            gone.add(len(lines))
        elif claim := exact_lines.CLAIM.match(line):      # on a line of its own or in front of a variable
            count.lines["claims"] += 1
            line = claim[1] + line[claim.end():]
            if not line.strip():
                gone.add(len(lines))
        lines.append(line.replace("\x00", "").rstrip() if "\x00" in line or line != line.rstrip() else line)
    kept: list[str] = []
    for number, line in enumerate(lines):
        if number in gone:
            continue
        # Of two empty lines that meet where something went away one stays, and none at the start of a block or of the file.
        if not line and any(at in gone for at in (number - 1, number - 2)) and (not kept or not kept[-1] or kept[-1].endswith("{")):
            continue
        kept.append(line)
    count.files += 1
    count.lines["before"] += len(lines)
    count.lines["after"] += len(kept)
    return "\n".join(kept)


def check(name: str, text: str) -> list[str]:
    return [f"{name}:{number}: {line.strip()[:150]}" for number, line in enumerate(text.split("\n"), 1) if RESIDUE.search(line)]


def links(tree: dict[str, bytes]) -> list[str]:
    """The links of the pages that lead nowhere, also those to a heading."""
    pages = {name: re.sub(r"^```.*?^```", "", data.decode(), flags=re.S | re.M) for name, data in tree.items()
             if name.endswith(".md") and not name.startswith("vendor/")}
    places = {name: {anchor(title) for title in re.findall(r"^#+ (.+)$", text, re.M)} for name, text in pages.items()}
    found = []
    for name, text in pages.items():
        for target, place in re.findall(r"\]\(([^)#\s]*)(?:#([^)\s]+))?\)", text):
            full = os.path.normpath(os.path.join(os.path.dirname(name), unquote(target))) if target else name
            if OTHER_BRANCH.search(target):
                found.append(f"{name}: {target} leads into another branch; link the branch, or name the file")
            if "://" in target:
                continue
            if full not in tree and not any(other.startswith(f"{full}/") for other in tree):
                found.append(f"{name}: there is no {target}")
            elif place and full in places and place not in places[full]:
                found.append(f"{name}: {full} has no heading #{place}")
    return found


def anchor(title: str) -> str:
    """What GitHub calls a heading in a link."""
    return re.sub(r"[^\w\- ]", "", re.sub(r"\]\([^)]*\)", "", title).lower()).replace(" ", "-")


def forms_of_ours() -> list[str]:
    """The functions of the game that are exact only with a form of ours."""
    return [row.name for row in levers.rows() if row.address and row.exact]


EDITOR_STATE = ROOT / "config/exact/editor/link_state.tsv"
#: What the pages say as long as it is so -> whether it still is.
CLAIMS = {
    "Every function of the game compiles": lambda: all(page.exact(row.cur) for row in ledger.read().values()),
    "**Two blocks of ours**": lambda: "do_turn" in forms_of_ours(),
    "**Three forms of ours**": lambda: set(forms_of_ours()) - {"do_turn"} == {"net_send_full_update", "get_screen_point", "set_ready"},
    "wrote it, byte for byte": lambda: identical(link_state.EXACT),
    "its exact build gives the original `campaign_editor.exe`": lambda: identical(EDITOR_STATE),
}


def identical(path: Path) -> bool:
    """Whether the last exact link that somebody banked gave the original."""
    return (state := link_state.read(path)) is not None and state.parts[-1].same == state.parts[-1].bytes


def outdated(tree: dict[str, bytes]) -> list[str]:
    """Sentences about the state of the work that our own figures refute. The pages have no figures: tools/compare.py measures them."""
    pages = {name: tree[name].decode() for name in ("README.md", "docs/exact-build.md")}
    if missing := [words for words in CLAIMS if not any(words in text for text in pages.values())]:
        return [f"CLAIMS in clean/source.py: no page says {words}" for words in missing]
    return [f"{name}: \"{words}\" is no longer so" for name, text in pages.items() for words, holds in CLAIMS.items()
            if words in text and not holds()]


def sync(tree: dict[str, bytes]) -> None:
    """Make the folder hold these files and no others. One that is right already keeps its date, for the next build."""
    for path in OUT.rglob("*"):
        if path.is_symlink() or (path.is_file() and str(path.relative_to(OUT)) not in tree):
            path.unlink()
    for folder in sorted((path for path in OUT.rglob("*") if path.is_dir()), reverse=True):
        if not any(folder.iterdir()):
            folder.rmdir()
    for name, data in tree.items():
        tsv.write_if_changed(OUT / name, data)


def files(count: Count) -> Iterator[tuple[str, bytes, list[tuple[str, int, str]]]]:
    """(name, contents, the lines that the exact build puts back) of each file that goes over."""
    for name in tracked(*FOLDERS):
        if name in LEFT_OUT:
            continue
        data, moved = (ROOT / name).read_bytes(), []
        if (not name.startswith("vendor/") or name.startswith(RECONSTRUCTED)) and name.endswith(CODE):
            ours, text = data.decode("latin-1"), code(name, data.decode("latin-1"), count)
            moved = [(name, *row) for row in exact_lines.rows(name, ours, text)]
            data = text.encode("latin-1")
        yield name, data, moved


def generate(lines: bool = True) -> Count:
    """`lines`: with the empty lines of the exact build, in the files that need them. Without them the tree is one to measure with."""
    count, wrong, tree, moved = Count(), [], {}, []
    for name, data, rows in files(count):
        tree[name] = data
        moved += rows
        if (not name.startswith("vendor/") or name.startswith(RECONSTRUCTED)) and name.endswith(CODE):
            wrong += check(name, data.decode("latin-1"))
    tree["LICENSE"] = (ROOT / "LICENSE").read_bytes()
    for path in sorted(PROJECT.rglob("*")):
        if path.is_file() and "__pycache__" not in path.parts:
            tree[{"gitignore": ".gitignore"}.get(path.name, str(path.relative_to(PROJECT)))] = build_files.filled(path.read_text()).encode()
    count.moved = {row[0] for row in moved if not row[0].startswith(EDITOR)}
    needed, for_editor = (exact_lines.needed(table) if lines else set() for table in (exact_lines.GAME, exact_lines.EDITOR))
    tree |= build_files.files([row for row in moved if row[0] in (count.moved if needed is None else needed)])
    tree |= editor.files()
    tree[f"{editor.TABLES}/exact-lines.tsv"] = build_files.lines([row for row in moved if for_editor is None or row[0] in for_editor])
    for name, text in guide.pages().items():
        wrong += check(name, text)
        tree[name] = text.encode()
    if wrong := wrong + links(tree) + outdated(tree):
        raise SystemExit("[clean] this does not belong in the source branch:\n  " + "\n  ".join(wrong))
    sync(tree)
    return count
