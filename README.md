# homm4-decomp

This repository reconstructs the C++ source of Heroes of Might and Magic IV Complete from the released Windows
program. Each function is compiled with the original compiler, Microsoft Visual C++ 6.0, and compared with the
English GOG release byte for byte. [Current scores](docs/scores.md)

It works like [homm3-decomp](https://github.com/sushi-shi/homm3-decomp) and uses the same commands.

You need your own copy of the game. The repository contains no game files.

## Getting started

You need [Nix](https://nixos.org/download) with flakes enabled and `heroes4.exe` of the English GOG release
(6,885,376 bytes).

```sh
nix develop .#build
homm4 init --exe /path/to/heroes4.exe
homm4 build
```

`homm4 init` checks the executable, makes a Wine prefix and compiles a small file with both compilers. `homm4 build`
compiles every unit that has source, compares it with the game and prints the scores. Everything it writes is in
`build/`, which Git ignores.

For now `homm4 build` without `--fast` refuses to start, like the tests and the other checks: first we match as many
functions as possible ([AGENTS.md](AGENTS.md#the-order-of-the-work)). A fresh checkout needs that first build once:
`HOMM4_ALLOW_CHECKS=1 homm4 build`.

## Working on a function

```sh
homm4 sema find abbreviate                  # its address
homm4 sema read 0x00401450                  # the original machine code in short form; `disasm` for all of it
homm4 sema c 0x00401450                     # Ghidra's C of it
homm4 build --fast abbreviate_number        # compile src/game/abbreviate_number.cpp and score it
homm4 sema diff 0x00401450 --summary        # what still differs
homm4 status functions --non-exact          # what is not finished
```

[Matching one function](docs/matching/README.md) goes through an example. The rules are in [AGENTS.md](AGENTS.md).

## Where things are

| Folder | Contents |
| --- | --- |
| `src/game`, `include/game` | the reconstructed source |
| `vendor` | library sources that the game contains |
| `config` | facts about the executable, imported names, compiler flags, scores: [config/README.md](config/README.md) |
| `scripts/homm4` | the tools: [how data flows through them](docs/tooling/data-flow.md) |
| `tools/` | readers of the [file formats](docs/formats/README.md) in Rust |
| `docs` | documentation |
| `nix`, `flake.nix` | the compilers and other programs |

Function names come from the linker map of a debug build of October 2002, through the homm4-symbols project.
