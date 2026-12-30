# Heroes of Might and Magic IV: New World

Heroes IV Complete 3.0 for Linux, the Mac and the browser, built from the
reconstructed C++ source. It should feel like the original and uses the same
maps, campaigns and saved games, and it fixes
[many of its mistakes](docs/optional-fixes.md).

**This version is not finished.** On Linux and in the browser single maps,
campaigns, the tutorial, fights, saving and loading work. So far only recorded
sessions of up to a month of game time have been played, and nobody has played
a whole map. Please report what goes wrong. Network games do not work.
[What is done and what is open](docs/porting.md#stages)

For Windows, take the
[engine branch](https://github.com/sushi-shi/homm4-decomp/tree/engine-complete-3.0).

You need your own copy of Heroes IV Complete, for example from GOG. The maps,
graphics and sound come from there.

The [campaign editor](docs/campaign-editor.md) uses the same game files. It
has the dialogs and tools of the original one, with
[a few differences](docs/campaign-editor.md#differences-from-the-original-editor).

## Branches

```text
decomp-complete-3.0
    |
    | export
    v
source-complete-3.0
    |
    | merge
    v
engine-complete-3.0
    |
    | merge
    v
new-world (you are here)
```

An **export** generates the whole branch from the one above it, so nobody edits
it by hand. A **merge** brings the new commits over.

| Branch | Contents |
| --- | --- |
| [`decomp-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0) | The reconstruction of Complete 3.0, the English version that GOG sells, with its evidence and tools. Every function of the game and of the campaign editor is identical to the original. |
| [`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0) | The same source without the tools. Its exact build still gives the original programs. It is the repository's default branch. |
| [`engine-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/engine-complete-3.0) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| `new-world` | The game and the campaign editor for Linux, the Mac and the browser. Not finished yet. |

A change starts on the branch that owns it and follows the arrows from there.
The page `docs/tooling/ripple.md` on the reconstruction's branch says how
changes move between branches.

## Play on Linux

With [Nix](https://nixos.org/download):

```sh
nix run github:sushi-shi/homm4-decomp/new-world#play -- /path/to/heroes4
nix run github:sushi-shi/homm4-decomp/new-world#campaign-editor -- /path/to/heroes4
```

The path is the installed game's folder, the one with `Data` and `Maps`. It is
remembered, so the next time you can leave it out. In a checkout of this
branch, `nix run .#play` and `nix run .#campaign-editor` do the same. The first
start builds the program.

Saved games and settings are in `~/.local/share/homm4`. When something goes
wrong, the newest folder in `~/.local/share/homm4/sessions` has a log and a
recording of what you did. Please attach it to your report.
`nix run .#play -- --replay <that folder>` plays it again.

If Nix says that `nix-command` or `flakes` is disabled, add
`--extra-experimental-features 'nix-command flakes'` after `nix`.

## Play on a Mac

This version is new. Nobody has played it on a Mac yet.

You need Apple's command line tools (`xcode-select --install`),
[CMake](https://cmake.org) and [Ninja](https://ninja-build.org):

```sh
git clone --branch new-world https://github.com/sushi-shi/homm4-decomp
cd homm4-decomp
tools/mac/build.sh
open "build/mac/Heroes IV.app"
open "build/mac/Heroes IV Campaign Editor.app"
```

The build script downloads pinned releases of SDL3, FFmpeg and Dear ImGui. Use
`tools/mac/build.sh --universal` for an application with both Apple silicon
and Intel code. On first start choose the installed Heroes IV folder. Saved
games, settings and recordings go under `~/Library/Application Support/homm4`.
[More about the Mac version](docs/porting.md#the-mac)

## Play in the browser

On Linux, with Nix:

```sh
git clone --branch new-world https://github.com/sushi-shi/homm4-decomp
cd homm4-decomp
nix run .#web
node web/serve.mjs build/web
```

Open the game (`heroes4.html`) or the editor (`campaign_editor.html`) at
the printed address in Chromium, Chrome or Edge.
Press "Choose your Heroes IV folder…" and pick the installed game's folder,
the one with `Data` and `Maps`. The page reads the files from your disk as the
game needs them; nothing is uploaded.

Saved games and settings are kept by the browser for that address. They are
still there when the page is loaded again, and they are gone when you clear
the site's data. For the full screen use the browser's own command (F11).

Firefox and Safari have not been tried.
[More about the browser version](docs/porting.md#the-browser)

## Build

| Command | Result |
| --- | --- |
| `nix run .` | Linux game, campaign editor and tests in `build/linux` |
| `nix run .#web` | Browser game, campaign editor and tests in `build/web` |
| `tools/mac/build.sh` | Mac: `build/mac/Heroes IV.app` and `build/mac/Heroes IV Campaign Editor.app` |

### Build without Nix

You need Clang, CMake 3.25 or newer, Ninja, SDL3 and FFmpeg.
For the editor, also set `HOMM4_IMGUI` to the source directory of Dear ImGui
1.93.1 before configuring.

```sh
cmake --preset linux
cmake --build --preset linux
```

[More about building and running](docs/porting.md#build-and-run)

## Reading the source

| Folder | Contents |
| --- | --- |
| [src/game](src/game) | The game: adventure map, towns, combat, computer players, campaigns, network play |
| [src/editor](src/editor), [include/editor](include/editor) | The campaign editor's window for these systems |
| [src/campaign_editor](src/campaign_editor), [include/campaign_editor](include/campaign_editor) | The part of the original editor that knows campaigns, maps and their objects |
| [src/dialogs](src/dialogs) | The editor controls, file picker and scripted input |
| [include/game](include/game) | Its headers |
| [include/platform](include/platform) | What the game asks of the system: window, sound, films, files |
| [src/platform](src/platform) | Services shared by the hosts and implementations for Linux, macOS and the browser |
| [vendor](vendor) | zlib and the editor font |
| [map-scripts](map-scripts/README.md) | What the events and quests of the game's 156 maps do, one folder for each map |

- [How the port works](docs/porting.md)
- [Errors in the original game](docs/bugs.md) and [the ones this version fixes](docs/optional-fixes.md)
- [How a hero grows](docs/heroes.md)
- [What the places on the map give](docs/places.md)
- [What a town brings, and what it costs](docs/towns.md)
- [How the computer plays, and what goes wrong](docs/computer-players.md)
- [Quick combat, and what it leaves out](docs/quick-combat.md)
- [What the texts promise and what the game does](docs/texts-and-effects.md)
- [What stays when the turn passes](docs/turn-change.md)
- [Cheats, hidden things and cut features](docs/cut-features.md)
- [What the archives still remember of older versions](docs/old-members.md)
- [What came from Heroes III](docs/heroes3.md)
- [What changed since the first release](docs/versions.md)
- [Limits of the engine](docs/engine-limits.md)
- [Integer types](docs/integer-types.md): `i32`, `u8` and the other names by size
- [File formats](docs/formats/README.md), [what goes along in a campaign](docs/formats/campaigns.md) and the [messages of the network game](docs/formats/network.md)

The names of classes, functions and global variables are nearly all the
original ones. Most names of headers, members, parameters and local variables
are not known, so they are ours.

## Contributing

Send here what only another system needs, and larger changes to the source
(`gh pr create --base new-world`). Say which systems you tested.
[AGENTS.md](AGENTS.md) has the rules.

| Branch | What to send there |
| --- | --- |
| [`decomp-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0) | Mistakes in the reconstruction. They reach this branch from there. |
| [`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0) | Nothing. It is generated from the first branch. |
| [`engine-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/engine-complete-3.0) | Small C++ improvements and bug fixes that the Windows game can use, too |
