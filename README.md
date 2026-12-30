# Heroes of Might and Magic IV Complete, engine branch

The C++ source of Heroes IV Complete 3.0 and of its campaign editor, which also
makes the maps, with small improvements. The game plays the same as the
original and uses the same maps, saved games and network messages. Compared
with the
[original source](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0),
this branch

- also builds the game as C++17 with Clang,
- names its integers by size ([Integer types](docs/integer-types.md)),
- can fix some of the original bugs when you turn on
  [`HOMM4_FIX_BUGS`](docs/optional-fixes.md).

Both are still 32-bit Windows programs. For other systems, see
[`new-world`](https://github.com/sushi-shi/homm4-decomp/tree/new-world).

You need your own copy of the game for the maps, graphics and sound.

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
engine-complete-3.0 (you are here)
    |
    | merge
    v
new-world
```

An **export** generates the whole branch from the one above it, so nobody edits
it by hand. A **merge** brings the new commits over.

| Branch | Contents |
| --- | --- |
| [`decomp-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0) | The reconstruction of Complete 3.0, the English version that GOG sells, with its evidence and tools. Every function of the game and of the campaign editor is identical to the original. |
| [`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0) | The same source without the tools. Its exact build still gives the original programs. It is the repository's default branch. |
| `engine-complete-3.0` | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm4-decomp/tree/new-world) | The game and the campaign editor for Linux, the Mac and the browser. Not finished yet. |

A change starts on the branch that owns it and follows the arrows from there.
The page `docs/tooling/ripple.md` on the reconstruction's branch says how
changes move between branches.

## Reading the source

| Folder | Contents |
| --- | --- |
| [src/game](src/game) | The game: adventure map, towns, combat, computer players, campaigns, network play |
| [include/game](include/game) | Its headers |
| [src/campaign_editor](src/campaign_editor), [include/campaign_editor](include/campaign_editor) | The campaign editor. It also compiles many files of the game |
| [vendor](vendor) | The libraries: zlib, [SmartHeap](vendor/smartheap-6.01/README.md) (reconstructed, like the game), and of Bink and Miles the headers and the names that their DLLs export. For the editor HTML Help and the resources of Objective Toolkit, both reconstructed |
| [map-scripts](map-scripts/README.md) | What the events and quests of the game's 156 maps do, one folder for each map |

- [Errors in the original game](docs/bugs.md) and [the ones this branch can fix](docs/optional-fixes.md)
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

## Build

A plain clone of the repository has the source branch, so name this one:

```sh
git clone --branch engine-complete-3.0 https://github.com/sushi-shi/homm4-decomp
cd homm4-decomp
```

On Linux with [Nix](https://nixos.org/download):

| Command | Compiler | Folder |
| --- | --- | --- |
| `nix run .` | Visual C++ 6.0 SP5 under Wine | `build` |
| `nix run .#cxx17` | Clang 21 | `build/cxx17` |

Both write `src/game/heroes4.exe` in the folder from the table. Add the path
of your English GOG executable to get its icon and its cursor. Without it they
are grey.

```sh
nix run .#cxx17 -- /path/to/heroes4.exe
```

The campaign editor is built with Visual C++ 6.0 only, alone or together with
the game:

```sh
nix run . -- /path/to/campaign_editor.exe
nix run . -- /path/to/heroes4.exe /path/to/campaign_editor.exe
```

It is written to `build/src/campaign_editor/campaign_editor.exe`. It cannot be
built without the original, the English one of GOG: the editor was linked with
Objective Toolkit, a library that is not published, and the build takes that
library out of your file, with the pictures. The editor's sources also read
the library's headers. They belong to its maker, so they are not in this
repository: the build fetches them from public repositories and checks that
they are the right ones. The Clang build has no editor yet. It compiles every
file that the editor shares with the game; the windows of MFC still need
[a few changes](docs/campaign-editor.md#with-clang) for it.

The first run downloads Visual C++ 6.0. If Nix says that `nix-command` or
`flakes` is disabled, add `--extra-experimental-features 'nix-command flakes'`
after `nix`.

## Run

Rename the `heroes4.exe` in your game folder, copy the built one there and
start it. The campaign editor belongs in the same folder. If Windows misses a
DLL, copy `binkw32.dll`, `Mss32.dll` and `Mp3dec.asi` from the folder `Data` to
the game folder. The game does not ask for its CD.

On Linux, start the game in a virtual desktop of Wine:

```sh
wine explorer /desktop=heroes4,1024x768 heroes4.exe
```

The original keeps its settings in the registry, and so does the built game.

The Clang build also needs `VCRUNTIME140.dll`. On Windows, install the x86
Visual C++ Redistributable. On Linux, Wine has its own version.

## Build without Nix

You need CMake 3.20 or newer, Ninja, Python 3.11 or newer, git for the headers of
the campaign editor, and two archives of
the [toolchain](https://github.com/sushi-shi/homm4-decomp/releases/tag/toolchain-vc6-sp5):
Visual C++ 6.0 SP5 and the DirectX 8.0 SDK. `nix develop` opens a shell that
has all of this, with the two variables set.

```sh
export HOMM4_MSVC_DIR=/path/to/homm4-toolchain-vc6-sp5/msvc
export HOMM4_DIRECTX_DIR=/path/to/homm4-toolchain-directx-8.0/directx

# Visual C++ 6.0. On Linux this needs Wine with 32-bit support.
cmake -S . -B build -G Ninja
cmake --build build

# Clang. This needs clang-cl, lld-link and the other LLVM 21 tools, but not Wine.
cmake -S . -B build/cxx17 -G Ninja -DHOMM4_CXX17=ON
cmake --build build/cxx17
```

With Visual C++ 6.0, linking comes last and can take some minutes without a
word. Wine uses its normal folder, `~/.wine`, unless you set `WINEPREFIX`.

On Windows, run the Visual C++ 6.0 commands in its own command prompt with the
DirectX SDK in front on `INCLUDE` and `LIB`, and leave out the two variables.

| Option | Meaning |
| --- | --- |
| `-DHOMM4_GAME_EXE=...` | Take the icon and the cursor from your `heroes4.exe`. |
| `-DHOMM4_EDITOR_EXE=...` | Build the campaign editor, with what it needs of your `campaign_editor.exe`. Visual C++ 6.0 only. |
| `-DHOMM4_EDITOR_HEADERS=...` | Take the headers of Objective Toolkit from this folder. `tools/editor_headers.py --out` makes one; without the option the build fetches them. |
| `-DHOMM4_FIX_BUGS=ON` | Fix [these bugs](docs/optional-fixes.md). |
| `-DHOMM4_LINK_MAP=ON` | Write `heroes4.map` or `campaign_editor.map` beside the program. |

The Clang build uses the C++17 language with the standard library of
Visual C++ 6.0, so newer library headers are not available. It checks at
compile time that what goes into saved games and network messages has the
sizes that Visual C++ 6.0 gives it ([tests/engine_types.cpp](tests/engine_types.cpp)).

### Visual C++ 6.0

Write the icon and the cursor first. Without the path they are grey:

```sh
python3 tools/retail_inputs.py /path/to/heroes4.exe
```

In Visual C++ 6.0 with the DirectX 8.0 SDK, open
[src/heroes4.dsw](src/heroes4.dsw) and choose `Win32 Release`. The project
files were not tried in Developer Studio yet. The campaign editor builds only
with CMake.

## Contributing

Send small C++ improvements and optional bug fixes to this branch, and say how
you checked that the game still behaves the same. For example, an integer that
becomes an enum must keep the numbers used in maps and saved games, and a
rewritten combat loop must draw the same random numbers in the same order.

Put a bug fix inside `#if HOMM4_FIX_BUGS` and add it to
[the list](docs/optional-fixes.md). [AGENTS.md](AGENTS.md) has the rules. Open
the pull request against this branch (`gh pr create --base engine-complete-3.0`).

| Branch | What to send there |
| --- | --- |
| [`decomp-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0) | Mistakes in the reconstruction. They reach this branch from there. |
| [`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0) | Nothing. It is generated from the first branch. |
| [`new-world`](https://github.com/sushi-shi/homm4-decomp/tree/new-world) | What only Linux, the Mac or the browser needs, and larger changes to the source |
