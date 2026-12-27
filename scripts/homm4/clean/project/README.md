# Heroes of Might and Magic IV Complete

The C++ source of Heroes IV Complete 3.0 for Windows, English version, with
both add-ons, The Gathering Storm and Winds of War. It was reconstructed from
the released program. Every function compiles to the machine code of the
original, and the [exact build](docs/exact-build.md) gives `heroes4.exe` as
the original linker wrote it, byte for byte. That page says what the exact
build adds to the sources; the
[state of the work](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0)
is on the branch of the decompilation.

You need your own copy of the game for the maps, graphics and sound.

This branch is generated. To change something, see
[Contributing](#contributing).

## Reading the source

| Folder | Contents |
| --- | --- |
| [src/game](src/game) | The game: adventure map, towns, combat, computer players, campaigns, network play |
| [include/game](include/game) | Its headers |
| [vendor](vendor) | The libraries: zlib, [SmartHeap](vendor/smartheap-6.01/README.md) (reconstructed, like the game), and of Bink and Miles the headers and the names that their DLLs export |
| [map-scripts](map-scripts/README.md) | What the events and quests of the game's 156 maps do, one folder for each map |

- [Errors in the original game](docs/bugs.md)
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
- [File formats](docs/formats/README.md), [what goes along in a campaign](docs/formats/campaigns.md) and the [messages of the network game](docs/formats/network.md)
- [How to build the original file, byte for byte](docs/exact-build.md)

The names of classes, functions and global variables are nearly all the
original ones. Most names of headers, members, parameters and local variables
are not known, so they are ours.

## Build

On Linux with [Nix](https://nixos.org/download):

```sh
nix run . -- /path/to/heroes4.exe
```

This writes `build/src/game/heroes4.exe`. The first run downloads
Visual C++ 6.0, which runs under Wine. The path is your English GOG
executable, and only its icon and its cursor are used. `nix run .` alone
gives the game grey ones.

If Nix says that `nix-command` or `flakes` is disabled, add
`--extra-experimental-features 'nix-command flakes'` after `nix`.

## Run

Rename the `heroes4.exe` in your game folder, copy the built one there and
start it. If Windows misses a DLL, copy `binkw32.dll`, `Mss32.dll` and
`Mp3dec.asi` from the folder `Data` to the game folder. The game does not ask
for its CD.

On Linux, start the game in a virtual desktop of Wine:

```sh
wine explorer /desktop=heroes4,1024x768 heroes4.exe
```

The original keeps its settings in the registry, and so does the built game.

## Build without Nix

You need CMake 3.20 or newer, Ninja, Python 3.11 or newer and two archives of
the [toolchain](https://github.com/sushi-shi/homm4-decomp/releases/tag/toolchain-vc6-sp5):
Visual C++ 6.0 SP5 and the DirectX 8.0 SDK. On Linux you also need Wine with
32-bit support. `nix develop` opens a shell that has all of this, and there
you can leave out the two folders.

```sh
cmake -S . -B build -G Ninja \
  -DHOMM4_MSVC_DIR=/path/to/homm4-toolchain-vc6-sp5/msvc \
  -DHOMM4_DIRECTX_DIR=/path/to/homm4-toolchain-directx-8.0/directx
cmake --build build
```

Linking comes last and can take some minutes without a word. Wine uses its
normal folder, `~/.wine`, unless you set `WINEPREFIX`.

On Windows, run this in a Visual C++ 6.0 command prompt with the DirectX SDK
in front on `INCLUDE` and `LIB`, and leave out the two folders.

| Option | Meaning |
| --- | --- |
| `-DHOMM4_GAME_EXE=...` | Take the icon and the cursor from your executable. |
| `-DHOMM4_LINK_MAP=ON` | Write `heroes4.map` beside the program. |
| `-DHOMM4_EXACT=ON` | Build [the original file, byte for byte](docs/exact-build.md). |

### Visual Studio

Write the icon and the cursor first. Without the path they are grey:

```sh
python3 tools/retail_inputs.py /path/to/heroes4.exe
```

In Visual C++ 6.0 with the DirectX 8.0 SDK, open
[src/heroes4.dsw](src/heroes4.dsw) and choose `Win32 Release`. The project
files were not tried in Developer Studio yet.

## Contributing

Changes made here are overwritten by the next export. Choose the branch
that fits:

| Branch | What to send there |
| --- | --- |
| [`decomp-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0) | Corrections to this source, its comments and these pages. It also has the evidence behind each name and each function, and the tools that compare them with the original. |
| [`engine-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/engine-complete-3.0) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm4-decomp/tree/new-world) | What only Linux or the browser needs. |

Each branch is merged into the next: decomp, this one, engine, new-world.
