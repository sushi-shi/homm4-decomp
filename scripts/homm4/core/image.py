"""homm4.core.image - which linked program a command works on.

The game, heroes4.exe, is the image `game`, and every command means it unless told otherwise. A row of config/project.toml with
`image = "KEY"` is one more program built from the same tree; `homm4 --image KEY COMMAND` selects it and hands the choice on to
every process that the command starts, as $HOMM4_IMAGE.

    what                game                        another image
    tables              config/retail/              config/retail/KEY/
    imported names      config/symbols/             config/symbols/KEY/
    source reviews      config/reviews/             config/reviews/KEY/
    units and flags     config/units.toml           config/units.KEY.toml
    ledger              config/match_baseline.tsv   config/match_baseline.KEY.tsv
    made by a build     build/{gen,objdiff,vc6,...} build/KEY/{gen,objdiff,vc6,...}
    graph               build.ninja                 build/KEY/build.ninja

`path` spells one of the game's paths for the selected image, and returns the game's unchanged: so nothing that the game's build
reads or writes moves. The toolchain, the Wine prefix and the programs in build/orig/ are shared.

A source that two programs compile is one file. Its `VA` and `DATA_AT` lines are the game's; where it stands in another image says
that image's table of placements, or a line `VA_AT(KEY, address, size)` where the table cannot know it.
"""
from __future__ import annotations

import os
import tomllib
from pathlib import Path

ENV = "HOMM4_IMAGE"
GAME = "game"
#: The game's row in config/project.toml.
GAME_PIN = "retail"
_ROOT = Path(__file__).resolve().parents[3]
#: Folders that every image has for itself.
_FOLDERS = ("build/gen", "build/objdiff", "build/delink", "build/pdb", "build/link", "build/debug", "build/vc6",
            "config/retail", "config/symbols", "config/reviews", "config/exact")
#: Files that every image has for itself: the name of the image stands in front of the suffix.
_FILES = ("config/units.toml", "config/match_baseline.tsv", "config/link_state.tsv",
          "docs/cleanup/levers.md", "docs/todos/reconstruction_debt.md", "docs/todos/order-of-sections.md")
#: Files of the root and of build/ that go into the image's folder there.
_MOVED = {"build.ninja": "build.ninja", "build/fast.ninja": "fast.ninja"}


def pins() -> dict[str, dict]:
    """Image -> its row of [inputs] in config/project.toml, the game first."""
    rows = tomllib.loads((_ROOT / "config/project.toml").read_text())["inputs"]
    return {GAME: rows[GAME_PIN]} | {row["image"]: row for row in rows.values() if "image" in row}


def selected() -> str:
    """The image of this process. An unknown one is an error, never the game."""
    key = os.environ.get(ENV) or GAME
    if key != GAME and key not in pins():
        raise SystemExit(f"${ENV}={key}: config/project.toml has the images {', '.join(pins())}")
    return key


KEY = selected()
IS_GAME = KEY == GAME


def pin() -> dict:
    """The row of the selected image: path, size and checksum of its program."""
    return pins()[KEY]


def filename(suffix: str = ".exe") -> str:
    """The selected program or its companion file, as it stands in that image's link folder."""
    return Path(pin()["path"]).with_suffix(suffix).name


def command() -> str:
    """The command prefix for this image, also in instructions shown after a failed link."""
    return "homm4" if IS_GAME else f"homm4 --image {KEY}"


def path(game: str) -> str:
    """One of the game's paths, relative to the checkout, as the selected image has it."""
    if IS_GAME:
        return game
    for folder in _FOLDERS:
        if game == folder or game.startswith(folder + "/"):
            top, _, name = folder.partition("/")
            rest = game[len(folder):]
            return f"{folder}/{KEY}{rest}" if top == "config" else f"build/{KEY}/{name}{rest}"
    if game in _FILES:
        stem, _, suffix = game.rpartition(".")
        return f"{stem}.{KEY}.{suffix}"
    if game in _MOVED:
        return f"build/{KEY}/{_MOVED[game]}"
    return game


def own(file: Path) -> bool:
    """Whether the claims of a source or header are the selected image's: for the game every file, for another image those of its own
    folders. A file that it shares with the game spells the game's addresses."""
    if IS_GAME:
        return True
    return any(Path(file).resolve().is_relative_to(_ROOT / top / pin()["sources"]) for top in ("src", "include"))


def select(argv: list[str]) -> list[str]:
    """Take `--image KEY` from the front of a command line and put it into the environment; the rest of the line."""
    key = None
    if argv[:1] == ["--image"] and len(argv) > 1:
        key, argv = argv[1], argv[2:]
    elif argv and argv[0].startswith("--image="):
        key, argv = argv[0].partition("=")[2], argv[1:]
    if key is not None:
        if key not in pins():
            raise SystemExit(f"homm4: no image {key}; config/project.toml has {', '.join(pins())}")
        os.environ[ENV] = key
        global KEY, IS_GAME
        KEY, IS_GAME = key, key == GAME          # the command line is read before any module asks
    return argv
