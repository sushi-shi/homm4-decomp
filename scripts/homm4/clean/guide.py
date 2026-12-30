"""homm4.clean.guide - the pages of the source branch that say the same as pages of ours.

    docs/engine-limits.md, docs/research/*, ... --without addresses, witnesses and tools--> build/clean/docs/*.md

A page is one of ours with another beginning, without the sections named in PAGES and without the places in the executable. A link to
a page that does not go over becomes plain text. The pages that only the source branch has stand in project/docs.
"""
from __future__ import annotations

import os
import re
from dataclasses import dataclass
from pathlib import PurePosixPath

from homm4.core.project import ROOT

ADDRESS = r"(?:from )?`?0x00[0-9A-Fa-f]{6}`?"
SEVERAL = rf"{ADDRESS}(?:(?:,\s|\sand\s|\sto\s)\s*{ADDRESS})*"
#: The places in the executable, with what belongs to them: brackets, a comma in front, the space.
PLACES = (re.compile(rf"\s*\((?:{SEVERAL})\)"), re.compile(rf"(?:,?\s+|(?<=\| )){SEVERAL}"))
#: One in front of other words in the same brackets or cell.
LEADING = re.compile(rf"(\(|\| )(?:{SEVERAL})[;,]\s+")
LINK = re.compile(r"(?<!!)\[([^\]]+)\]\(([^)\s]+)\)")
WORD = re.compile(r"[A-Za-z]{2,}")
HEADING = re.compile(r"^(#{2,6}) (.+)$", re.M)
TAG = re.compile(r"\*\*\[(?:cut|hidden|debug)\]\s?")


@dataclass(frozen=True)
class Page:
    """How one of our pages becomes one of the source branch."""
    source: str
    beginning: str                              # its title and what stands in front of the first section; without one, ours goes over
    leave: tuple[str, ...] = ()                 # sections that stay here
    columns: tuple[str, ...] = ()               # columns of a table that stay here
    drop: tuple[str, ...] = ()                  # paragraphs, items and sentences that hold one of these stay here
    least: float = 0.7                          # the part of the words that must go over: with less, ours has changed and this has not


BACK = "[Source guide](README.md)"
FORMATS = "[File formats](README.md)"       # the same in docs/formats
PAGES = {
    "docs/engine-limits.md": Page("docs/engine-limits.md", f"""# Limits of the engine

{BACK} | [File formats](formats/README.md)

How much of everything the game can hold, and what happens first when there is more. For those who make maps or change
the program. The link behind a number is the file that sets it.
"""),
    "docs/versions.md": Page("docs/versions/first-release-to-complete.md", f"""# What changed since the first release

{BACK} | [Errors in the original game](bugs.md) | [File formats](formats/README.md)

Heroes IV Complete 3.0 is the first release of March 2002 with two add-ons, The Gathering Storm and Winds of War, and with
the corrections of a year. This page says what is different in the program: what a player meets, and what somebody who
makes maps or changes the game should know. The texts and tables of the game lie in other files and were not compared.

The code of the programs was compared, not the running games. A name such as `sanctuary_ended` is a function of this source.
Nearly all of it is later than version 1.1 of July 2002.
""", leave=("The rest",)),
    "docs/heroes3.md": Page("docs/research/ancestry.md", "", leave=("How it was compared", "Not settled"),
                            drop=("The debug build of October 2002", "Heroes IV has a debug build", "stand in its Dreamcast",
                                  "The bodies are our reconstructions", "compile to the machine code", "after that build")),
    "docs/bugs.md": Page("docs/research/bugs.md", f"""# Errors in the original game

{BACK} | [How the computer plays](computer-players.md) | [Cheats, hidden things and cut features](cut-features.md) | [What changed since the first release](versions.md)

What goes wrong in Complete 3.0, in the order in which a player meets it: combat first, the making of maps last. Each entry says what
one sees, when, and how to try it.

- **[crash]** stands in front of what ends the game, or makes it hang.
- **(seen)** at the end: somebody has done it in the running original game. **(measured)**: nobody has tried it, but the data show it,
  too: the 176 maps of the game, its texts, tables and sounds, or saved games. **(read)**: it stands in the code, and nobody has
  tried it yet. So an entry with "read" can still turn out to be harmless.

The source keeps the errors of the game and marks each with a comment that starts with `Retail bug:`, also those that no player can
notice:

```sh
grep -rn "Retail bug:" src include
```

The [branch of the decompilation](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0) has a program that writes small maps
on which some of these errors show themselves on the first or second day.
""", leave=("Where it comes from",)),
    "docs/computer-players.md": Page("docs/research/computer-players.md", "", drop=("The number at the end is the",)),
    "docs/heroes.md": Page("docs/research/heroes.md", "", drop=("The number in parentheses is the",)),
    "docs/places.md": Page("docs/research/places.md", "", columns=("Where",), drop=("The number at the end is the",)),
    "docs/towns.md": Page("docs/research/towns.md", "", drop=("The number at the end is the",)),
    "docs/quick-combat.md": Page("docs/research/quick-combat.md", "", columns=("Function",),
                                 drop=("The number at the end is the", "the debug build of 2002", "So\nnothing was lost")),
    "docs/texts-and-effects.md": Page("docs/research/texts-and-effects.md", "", columns=("Where",),
                                      drop=("The address is that of", "The masteries for magic stand")),
    "docs/turn-change.md": Page("docs/research/turn-change.md", ""),
    "docs/cut-features.md": Page("docs/research/dead-code.md", f"""# Cheats, hidden things and cut features

{BACK} | [Errors in the original game](bugs.md) | [What the archives still remember](old-members.md)

Features that were planned and never came, and things that work but are never shown. All of this is read in the source and in the data,
not played through. The code that the game never runs has a comment that starts with `Never called`, `Never read`, `Unreachable` or
`Unused`.
""", leave=("Where it comes from",)),
    "docs/old-members.md": Page("docs/research/old-members.md", f"""# What the archives still remember

{BACK} | [Archives](formats/archives.md) | [Cheats, hidden things and cut features](cut-features.md)

The game changes an archive `.h4r` without clearing the old bytes: a new version of a file in it goes where there is room, and the
old one stays until something is written over it. So four archives of Complete 3.0 still hold older texts, sounds and pictures that
no version of the game shows any more.
""", leave=("Directories", "How it was read")),
    "docs/formats/README.md": Page("docs/formats/README.md", """# File formats

[Source guide](../README.md) | [Limits of the engine](../engine-limits.md) | [What changed since the first release](../versions.md)

Every file and record that the game or its campaign editor reads, with a drawing of its bytes and an example from the files of the
game.
""", leave=("Two readers", "Checks", "Put together again", "Images"), columns=("Rust", "read", "there and back"),
        drop=("Two columns say", "**read**:", "**there and back**:", "Nothing was", "`rebuild` does", "The gzip around", "addresses are")),
    "docs/formats/archives.md": Page("docs/formats/archives.md", """# Archives

[File formats](README.md) | [Maps and campaigns](maps.md) | [Saved games](saved-games.md) | [Tables and texts](tables.md)

A file `*.h4r` holds many small ones, its members, and a directory of their names. The game reads and writes it with
`t_resource_file_dir` in [resource_file_dir.cpp](../../src/game/resource_file_dir.cpp).

A packed member is what zlib 1.1.3 makes at its default level, behind a gzip header without name and time. Saved games, maps and
campaigns are packed in the same way.
""", leave=("Packing", "A folder for an archive")),
    "docs/formats/maps.md": Page("docs/formats/maps.md", "", drop=("What the matched readers",)),
    "docs/formats/campaigns.md": Page("docs/formats/campaigns.md", "", columns=("Written", "Read")),
    "docs/formats/scripts.md": Page("docs/formats/scripts.md", """# Scripts

[File formats](README.md) | [Maps and campaigns](maps.md) | [Saved games](saved-games.md) | [Tables and texts](tables.md)

What an event or a quest of a map does. A script is a tree: each part is a word (a text, `uint16` length and letters, whose case does
not matter), then its arguments, which can be further parts. In front of the tree stands a `uint16` version, 2 in all files of the
game:

    02 00  03 00 "seq"  02 00            two actions follow
             0A 00 "take_creature"  ...  their arguments follow the word
             09 00 "rem_event"

The game makes an object for each part: `t_abstract_script_action::reconstruct_from_map` finds the class of an action by its word,
and `read_from_map` of the class reads the arguments. The game crashes on a word that it does not know. Saved games hold the same
trees in another form.
""", leave=("From a map to a text and back",),
        drop=("Found by comparing names",)),
    "docs/formats/saved-games.md": Page("docs/formats/saved-games.md", """# Saved games

[File formats](README.md) | [Archives](archives.md) | [Maps and campaigns](maps.md) | [Scripts](scripts.md) | [Network messages](network.md)

A file `*.h4s` is one stream of gzip, packed like the members of [an archive](archives.md). This page shows how it is built and what
its fields cannot tell. The fields themselves, in the order of the file, are what the function `read` of each class reads.

All numbers are little-endian. A text is an `int16` length and its bytes. The game keeps no lengths of parts and no marks between them,
so one wrong field moves everything behind it.

In the drawings a number in brackets is the size of a field in bytes: `day(2)`. `name(text)` is a text, `n(2)` a number of things that
follow, `n x (...)` these things. A number in front of a bracket is a value that always stands there, mostly the version of the part:
`23(2)`. The drawings show what the game writes; [Versions](#versions) says what older files do not have.
""", leave=("What was checked",), columns=("Types",),
        drop=("has what they are made of", "Its reader is", "`show`", "The lists call")),
    "docs/formats/network.md": Page("docs/formats/network.md", "", columns=("Written by",)),
    "docs/formats/images.md": Page("docs/formats/images.md", "", leave=("Read from",)),
    "docs/formats/sprites.md": Page("docs/formats/sprites.md", "", leave=("Read from",)),
    "docs/formats/terrain.md": Page("docs/formats/terrain.md", "", leave=("Read from",)),
    "docs/formats/tables.md": Page("docs/formats/tables.md", ""),
    "docs/formats/sounds.md": Page("docs/formats/sounds.md", ""),
    "docs/formats/actors.md": Page("docs/formats/actors.md", ""),
    "docs/formats/battlefield.md": Page("docs/formats/battlefield.md", ""),
    "docs/formats/settings.md": Page("docs/formats/settings.md", ""),
}


def blocks(text: str) -> list[str]:
    """Paragraphs, lists, tables and fences: what empty lines divide, a fence whole."""
    found, fence = [], False
    for part in text.strip("\n").split("\n\n"):
        if fence:
            found[-1] += "\n\n" + part
        else:
            found.append(part.strip("\n"))
        fence ^= part.count("```") % 2 == 1
    return [part for part in found if part.strip()]


def sections(text: str) -> list[tuple[str, str, str]]:
    """(marks, title, body) of each section behind the beginning; a fence has no headings here."""
    parts = HEADING.split(text)
    return [(parts[at], parts[at + 1], parts[at + 2]) for at in range(1, len(parts), 3)]


def cells(row: str) -> list[str]:
    return [cell.strip() for cell in row.strip().strip("|").split("|")]


def cut_table(text: str, page: Page) -> str:
    """Without the columns that stay here, and without a column that only had addresses."""
    rows = [row for row in text.split("\n")]
    prefix = rows[0][:len(rows[0]) - len(rows[0].lstrip())]
    parsed = [cells(row) for row in rows]
    parsed = [row for row in parsed if not any(word in " | ".join(row) for word in page.drop)]
    gone = {at for at, title in enumerate(parsed[0]) if title in page.columns
            or (len(parsed) > 2 and all(at < len(row) and not row[at] for row in parsed[2:]))}
    return "\n".join(prefix + "| " + " | ".join(cell for at, cell in enumerate(row) if at not in gone) + " |" for row in parsed)


def without_places(text: str) -> str:
    text = LEADING.sub(r"\1", text)
    for pattern in PLACES:
        text = pattern.sub("", text)
    return re.sub(r"[ \t]+(?=[.,;:](?:\s|$))", "", text)


def prose(block: str, page: Page) -> str:
    """A paragraph or a list. A line that held only an address goes away with it."""
    items = re.split(r"\n(?=\s*(?:[-*]|\d+\.) )", block)
    kept = []
    for item in items:
        item = without_places(TAG.sub("**", item))
        if any(word in item for word in page.drop):
            item = " ".join(part for part in re.split(r"(?<=[.!?])\s+(?=[A-Z`\"])", item) if not any(word in part for word in page.drop))
        if item.strip(" -*\n"):
            kept.append("\n".join(line.rstrip() for line in item.split("\n") if line.strip()))
    return "\n".join(kept)


def relinked(text: str, page: Page, name: str) -> str:
    """Links as they are from the new place; plain text where the target does not go over."""
    where = {spec.source: page_name for page_name, spec in PAGES.items()}

    def link(match: re.Match[str]) -> str:
        label, target = match.groups()
        if "://" in target or target.startswith("#"):
            return match[0]
        path, _, anchor = target.partition("#")
        full = os.path.normpath(PurePosixPath(page.source).parent / path)
        if full.startswith(("src/", "include/")):
            if not (ROOT / full).is_file():
                raise SystemExit(f"[clean] {page.source}: {target} does not exist")
        elif full in where:
            full = where[full]
        else:
            return label
        return f"[{label}]({os.path.relpath(full, PurePosixPath(name).parent)}{'#' + anchor if anchor else ''})"

    return LINK.sub(link, text)


def convert(name: str, page: Page) -> str:
    if not (ROOT / page.source).is_file():
        raise SystemExit(f"[clean] {name} is made from {page.source}, which is not there")
    text = (ROOT / page.source).read_text()
    out, depth, ours = [], None, 0
    if not page.beginning:
        out = [prose(block, page) if not block.startswith(("#", "|", "[", "```")) else block for block in blocks(text[:HEADING.search(text).start()])]
    known = {title for _, title, _ in sections(text)}
    if unknown := {*page.leave} - known:
        raise SystemExit(f"[clean] {page.source} has no section {', '.join(sorted(unknown))}")
    for marks, title, body in sections(text):
        if depth and len(marks) > depth:
            continue
        depth = None
        if title in page.leave:
            depth = len(marks)
            continue
        ours += len(WORD.findall(body))
        made = []
        for block in blocks(body):
            if block.startswith("```") or re.match(r" {4}", block):     # in two columns, so an address leaves its room
                made.append("\n".join(re.sub(rf", {ADDRESS}", lambda place: " " * len(place[0]), line).rstrip() for line in block.split("\n")))
            elif block.lstrip().startswith("|"):
                made.append(cut_table("\n".join(map(without_places, block.split("\n"))), page))
            else:
                made.append(prose(block, page))
        made = [block for block in made if block.strip()]
        out += [f"{marks} {without_places(title)}", *made]
    if (theirs := len(WORD.findall(" ".join(out)))) < page.least * ours:
        raise SystemExit(f"[clean] {name} has {theirs} of the {ours} words of {page.source}: say in PAGES what stays here, or write it anew")
    text = relinked("\n\n".join(part for part in out if part.strip()) + "\n", page, name)
    if page.beginning:
        return page.beginning + "\n" + text
    line = FORMATS if "formats/" in name else BACK
    return text if text.split("\n\n")[1].startswith(line) else text.replace("\n\n", f"\n\n{line}\n\n", 1)      # many of ours have the line


def pages() -> dict[str, str]:
    ours = {str(path.relative_to(ROOT)) for folder in ("docs", "docs/formats", "docs/research", "docs/versions") for path in (ROOT / folder).glob("*.md")}
    if new := ours - {page.source for page in PAGES.values()} - {"docs/README.md", "docs/scores.md"}:
        print(f"[clean] no page of the source branch is made from {', '.join(sorted(new))}")
    return {name: convert(name, page) for name, page in PAGES.items()}
