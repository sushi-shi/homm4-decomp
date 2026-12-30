# homm4-decomp

This repository reconstructs the C++ source of Heroes of Might and Magic IV
Complete 3.0 from the released Windows programs. Every function of the game
and of the campaign editor compiles to the machine code of the original with
the original compiler. The game is identical to the English GOG release, byte
for byte, once the linker is given
[what only chance decided in the original](docs/reference/exact-link.md). The
campaign editor is too; its link also takes the two libraries of Objective
Toolkit out of your copy.

This branch, `decomp-complete-3.0`, is where that work happens. It has the
source with the original addresses, the evidence behind it and the tools that
compare it with the originals.

**To play the game on Linux, the Mac or in the browser, use
[`new-world`](https://github.com/sushi-shi/homm4-decomp/tree/new-world), which
is not finished yet. To read or build the source, use
[`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0).**

You need your own copies of the original programs. The repository contains no
game files.

## Branches

```text
decomp-complete-3.0 (you are here)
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
new-world
```

An **export** generates the whole branch from the one above it, so nobody edits
it by hand. A **merge** brings the new commits over.

| Branch | Contents |
| --- | --- |
| `decomp-complete-3.0` | The reconstruction of Complete 3.0, the English version that GOG sells, with its evidence and tools. Every function of the game and of the campaign editor is identical to the original. |
| [`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0) | The same source without the tools. Its exact build still gives the original programs. It is the repository's default branch. |
| [`engine-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/engine-complete-3.0) | Small C++ improvements and optional bug fixes. The game plays the same, and saves and maps stay compatible. |
| [`new-world`](https://github.com/sushi-shi/homm4-decomp/tree/new-world) | The game and the campaign editor for Linux, the Mac and the browser. Not finished yet. |

A fix made here follows the arrows and reaches the branches below.
[How changes move between branches](docs/tooling/ripple.md)

## Getting started

You need [Nix](https://nixos.org/download) with flakes enabled and these files:

| Variable | File |
| --- | --- |
| `HOMM4_EXE` | `heroes4.exe` from the English GOG release |
| `HOMM4_EDITOR_EXE` | `campaign_editor.exe` from the same release, for work on the editor |

```sh
git clone --branch decomp-complete-3.0 https://github.com/sushi-shi/homm4-decomp
cd homm4-decomp
nix develop .#build
export HOMM4_EXE=/path/to/heroes4.exe
homm4 init
```

The first `nix develop` downloads the original compilers from this
repository's [releases](https://github.com/sushi-shi/homm4-decomp/releases).
`homm4 init` checks your file and the compilers and sets up Wine.

Then build the game and compare it with yours:

```sh
ninja objects
homm4 link            # build/link/heroes4.exe, by the original linker alone
homm4 link --exact    # build/link/exact/heroes4.exe, with the table of what chance decided
```

The second file must be identical to the original as its linker wrote it, and
the command checks that. Everything it writes is in `build/`, which Git
ignores.

The campaign editor is the second program on this branch. Put
`--image editor` in front of a command to work on it:

```sh
homm4 --image editor init --exe /path/to/campaign_editor.exe
homm4 --image editor build
homm4 --image editor link --exact    # the original file, byte for byte
```

`init` also fetches the headers of Objective Toolkit, a library that the
editor was built with. They belong to its maker and are not in this
repository. [Images](docs/tooling/images.md) covers the code that both
programs share and how the editor is linked.

## Working on a function

Most functions have a claim such as `VA(0x00401450, ...)` with the address of
the original. To compare one with the original, look at what is known about
it, change the source and rebuild its file:

```sh
homm4 sema find abbreviate              # addresses by name
homm4 sema read 0x00401450              # the original machine code in short form
homm4 sema shape abbreviate_number      # the same file in the debug build of 2002
homm4 build --fast abbreviate_number    # compile src/game/abbreviate_number.cpp and score it
homm4 sema diff 0x00401450 --summary    # what still differs
```

`homm4 status functions` lists the scores. [Matching one function](docs/matching/README.md)
goes through an example, and the full method is in [AGENTS.md](AGENTS.md). The
commands are those of [homm3-decomp](https://github.com/sushi-shi/homm3-decomp)
wherever both projects have them.

## Documentation

- [All pages](docs/README.md)
- [Match scores](docs/scores.md) of both programs
- [Source written only to please the compiler](docs/cleanup/levers.md), which
  still needs a natural form
- [Fields whose purpose is unknown](docs/todos/unresolved-data-fields.md)
- [Errors in the original game](docs/research/bugs.md) and its
  [file formats](docs/formats/README.md)
- [Scripts of the game's 156 maps](map-scripts/README.md), without the texts
  that the player reads

## Pinned executables

The tools accept only these versions and check size and SHA-256, which are in
[config/project.toml](config/project.toml). Each program needs its own
executable. The other releases supply evidence for the game.

| File | Version | Compiler |
| --- | --- | --- |
| `heroes4.exe` | Complete 3.0, English, GOG, December 2002 | Visual C++ 6.0 SP5 |
| `campaign_editor.exe` | The campaign editor of the same release. It also has [functions that the game dropped](docs/matching/second-target.md#the-campaign-editor-of-complete) | Visual C++ 6.0 SP5 |
| `heroes4.exe` | Complete 3.0, Traditional Chinese: a [second target](docs/matching/second-target.md) | Visual C++ 6.0 without a service pack |
| `heroes4.exe` | 1.1, Simplified Chinese | Visual C++ 6.0 SP5 |
| `heroes4.exe` | 2.2, English. It tells `homm4 mac` what changed between the versions | Visual C++ 6.0 SP5 |
| `Heroes 4.pef` | 2.2.2 for the Mac. It shows [helpers that it still calls](docs/matching/mac-program.md) | CodeWarrior for PowerPC |

## License

The project's own source and tools are [CC0 1.0](LICENSE). Files with their
own notices, such as those in `vendor/`, keep their terms;
[vendor/README.md](vendor/README.md) says where each comes from. The original
programs, the compilers and the game's data are not covered.
