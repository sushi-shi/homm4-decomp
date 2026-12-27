"""homm4.map_scripts - map-scripts/: what the events and quests of the game's own maps do, one folder for each map.

    the player's Data/*.h4r, Maps/*.h4c --homm4-oracle scripts --without-texts--> one text for each file
        --cut at its events--> map-scripts/campaigns/EDITION/CAMPAIGN/NUMBER MAP/{map,timed,quests,...}.txt
                               map-scripts/single maps/MAP/...
                               map-scripts/README.md, the list

What the players read (messages, the log of a quest, the story) is the game's own text. The oracle writes only its length, and of
the head of a map only the lines of HEAD go over. Maps/Contest Maps is left out: players made those.

    homm4 map-scripts INSTALL            compare the folder with the maps of an installed game
    homm4 map-scripts INSTALL --write    write it again
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

from homm4.core.project import ROOT
from homm4.parity import ORACLE

FOLDER = ROOT / "map-scripts"
#: The archives with the campaigns of each edition. updates.h4r replaces the six of heroes4.h4r.
EDITIONS = {"updates.h4r": "Heroes IV", "storm.h4r": "The Gathering Storm", "x2.h4r": "Winds of War"}
TUTORIAL = ("heroes4.h4r", "game_maps.single.Tutorial.h4d")
#: The lines of a map's head that say how it is played, and nothing of what it tells.
HEAD = re.compile(r"(?:version \d|name |difficulty \d|  colou?r \d|  team \[|events: \d)")
#: The first word of an event -> the file that it goes into. All others belong to a town, an army, a mine or a garrison.
KINDS = {"timed": "timed", "triggerable": "triggerable", "continuous": "continuous", "placed": "placed", "quest": "quests"}
OWNED = "towns and armies"


@dataclass
class Map:
    folder: Path                                    # below map-scripts/
    head: list[str] = field(default_factory=list)
    events: dict[str, list[str]] = field(default_factory=lambda: defaultdict(list))

    def files(self) -> dict[Path, str]:
        texts = {"map": "\n".join(self.head), **{kind: "\n\n".join(events) for kind, events in self.events.items()}}
        return {self.folder / f"{name}.txt": f"{text}\n" for name, text in texts.items()}

    def count(self) -> int:
        return sum(map(len, self.events.values()))


def oracle(*arguments: str | Path) -> str:
    done = subprocess.run([ORACLE, *arguments], capture_output=True)
    if done.returncode:
        raise SystemExit(f"[map-scripts] homm4-oracle {' '.join(map(str, arguments))}:\n{done.stderr.decode(errors='replace')}")
    return done.stdout.decode()


def file_name(name: str) -> str:
    """A name that every file system takes."""
    return re.sub(r'[/\\:*?"<>|]+', "-", name).strip(" .") or "without a name"


def heads(shown: str) -> tuple[str, dict[int, list[str]]]:
    """The name of the campaign, and the head of each map."""
    title, found, current = "", {}, None
    for line in shown.splitlines():
        if start := re.fullmatch(r"map (\d+), \d+ bytes", line):
            current = found.setdefault(int(start[1]), [])
        elif current is None:
            title = title or (line[5:] if line.startswith("name ") else "")
        elif HEAD.match(line) and not (line.startswith("name ") and any(one.startswith("name ") for one in current)):
            current.append(line)
    return title, found


def blocks(text: str) -> list[tuple[int, str, str]]:
    """The events of a file: its map, the file for its kind, and its text with the object that has it in front."""
    found, comment = [], []
    for part in re.split(r"\n{2,}", text.strip("\n")):
        lines = part.split("\n")
        if not lines[-1].startswith("at ") and not any(line.startswith("at ") for line in lines):
            comment = [line for line in lines if not line.startswith("# map ")]
            continue
        start = next(number for number, line in enumerate(lines) if line.startswith("at "))
        kind = KINDS.get(lines[start + 1].split()[0], OWNED)
        found.append((int(lines[start].split()[1]), kind, "\n".join([*comment, *([""] if comment else []), *lines])))
    return found


def maps(place: Path, *source: str | Path, campaign: str = "") -> list[Map]:
    """The maps of one file. A campaign has a folder with one for each map."""
    title, found = heads(oracle("show", *source))
    text = oracle("scripts", "--without-texts", *source)
    if campaign:
        place = place / file_name(f"{campaign} - {title}")
    made = {}
    for number, head in sorted(found.items()):
        name = next((line[5:] for line in head if line.startswith("name ")), "")
        made[number] = Map(place / f"{number + 1} {file_name(name)}" if campaign else place, head)
    events = blocks(text)
    if len(events) != len(re.findall(r"^at ", text, re.M)):
        raise SystemExit(f"[map-scripts] {source[-1]}: not every event was found")
    for number, kind, event in events:
        made[number].events[kind].append(event)
    return list(made.values())


def sources(install: Path) -> list[tuple[tuple, dict]]:
    found = []
    for archive, edition in EDITIONS.items():
        for line in oracle("list", install / "Data" / archive).splitlines():
            member = line.split("\t")[1]
            if member.lower().startswith("game_maps."):
                campaign = member.split(".")[2].replace("_Campaign", "").replace(" Campaign", "")
                found.append(((Path("campaigns") / edition, install / "Data" / archive, member), {"campaign": campaign}))
    found.append(((Path("single maps/Tutorial"), install / "Data" / TUTORIAL[0], TUTORIAL[1]), {}))
    for file in sorted((install / "Maps").iterdir()):
        if file.suffix.lower() == ".h4c":
            found.append(((Path("single maps") / file_name(file.stem), file), {}))
    return found


README = """# Scripts of the maps

What the events and quests of the {maps} maps of Heroes of Might and Magic IV Complete do: {campaigns} maps of the campaigns, the
tutorial and {single} single maps. Each map has a folder:

| File | Contents |
| --- | --- |
| `map.txt` | size, players and number of events |
| `timed.txt` | events on a day |
| `placed.txt` | events at a place on the map |
| `triggerable.txt` | events that another script calls with `gosub` |
| `continuous.txt` | events that are looked at all the time |
| `quests.txt` | seers' huts, quest guards and quest gates |
| `towns and armies.txt` | what a town, an army, a mine or a garrison does when somebody comes or fights |

[Scripts](../docs/formats/scripts.md) explains the language. `<text, 312 letters>` stands where the game shows a text to the
player: these texts are the game's own and are not here. Such a file is for reading. To get the whole text from your own copy of
the game, and a map back from a text that you changed, use `homm4-oracle`, a tool of the branch `decomp-complete-3.0`:

```sh
homm4-oracle scripts maps/Name.h4c > name.txt
homm4-oracle compile name.txt New.h4c maps/Name.h4c
```

That branch also has the command that writes this folder, `homm4 map-scripts`. The contest maps are not here, because players
made them.
"""


def listing(found: list[Map]) -> str:
    single = sum(one.folder.parts[0] != "campaigns" for one in found)
    lines = [README.format(maps=len(found), campaigns=len(found) - single, single=single - 1)]
    group = None
    for one in found:
        above = one.folder.parent
        if above != group:
            group = above
            name = " / ".join(above.parts[1:]) if above.parts[0] == "campaigns" else "Single maps"
            lines += ["", f"## {name}", "", "| Map | Events and quests |", "| --- | ---: |"]
        target = str(one.folder).replace(" ", "%20").replace("(", "%28").replace(")", "%29")
        lines.append(f"| [{one.folder.name}]({target}) | {one.count()} |")
    return "\n".join([*lines, ""]).replace("\n\n\n", "\n\n")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 map-scripts", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("install", type=Path, help="the folder of the installed game, with Data and Maps")
    parser.add_argument("--write", action="store_true", help="write the folder instead of comparing it")
    args = parser.parse_args(argv)
    if not ORACLE.is_file():
        raise SystemExit("[map-scripts] `cargo build --release` in tools/ makes homm4-oracle")
    with ThreadPoolExecutor(8) as pool:
        found = [one for some in pool.map(lambda job: maps(*job[0], **job[1]), sources(args.install)) for one in some]
    wanted = {FOLDER / path: text for one in found for path, text in one.files().items()} | {FOLDER / "README.md": listing(found)}
    there = {path for path in FOLDER.rglob("*") if path.is_file()} if FOLDER.is_dir() else set()
    if args.write:
        if FOLDER.is_dir():
            shutil.rmtree(FOLDER)
        for path, text in wanted.items():
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
    different = sorted((there ^ wanted.keys()) | {path for path in there & wanted.keys() if path.read_text() != wanted[path]})
    print(f"[map-scripts] {len(found)} maps, {sum(one.count() for one in found)} events and quests, {len(wanted)} files; "
          f"{len(different)} {'written anew' if args.write else 'different'}")
    if not args.write:
        print("".join(f"  {path.relative_to(ROOT)}\n" for path in different[:20]), end="")
    return bool(different) and not args.write


if __name__ == "__main__":
    raise SystemExit(main())
