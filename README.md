# homm4-decomp

This repository reconstructs the C++ source of Heroes of Might and Magic IV
Complete 3.0 from the released Windows program. Each function is compiled with
the original compiler and compared with the English GOG release, byte for byte.

The reconstruction is not finished, and it does not build a game that runs yet.
Nearly every function has source: 98.69% of the game's own code, by size, has
compiled to the original bytes (25 December 2026). Some of these functions
differ again at the moment, because what this compiler writes also depends on
the rest of the file. The [scores by file](docs/scores.md) are older than that.

You need your own copy of the original program. The repository contains no game
files.

## Branches

| Branch | Contents |
| --- | --- |
| `decomp-complete-3.0` | The reconstruction, its evidence and tools |

The other branches will follow those of
[homm3-decomp](https://github.com/sushi-shi/homm3-decomp#branches): the same
source without the tools, small improvements to it, and ports to other systems.

## Getting started

You need [Nix](https://nixos.org/download) with flakes enabled and this file:

| Variable | File |
| --- | --- |
| `HOMM4_EXE` | `heroes4.exe` from the English GOG release (6,885,376 bytes) |

```sh
nix develop .#build
export HOMM4_EXE=/path/to/heroes4.exe
homm4 init
homm4 build --fast abbreviate_number
```

The first `nix develop` downloads the original compilers and builds the other
tools. `homm4 init` checks the program, sets up Wine and tries both compilers.
`homm4 build --fast` compiles a source file, compares it with the original and
prints its score. The first time it also compiles the files that this one refers
to, for their names. Everything it writes is in `build/`, which Git ignores.

`homm4 build` alone compiles all source files. It refuses to start for now, like
the other checks of the whole tree: [matching comes first](AGENTS.md#the-order-of-the-work).

## Working on a function

Functions have a claim such as `VA(0x00401450)` with the address of the
original. To compare one with the original, look at what is known about it,
change the source and rebuild its file:

```sh
homm4 sema find abbreviate                  # addresses by name
homm4 sema read 0x00401450                  # the original machine code in short form
homm4 sema shape abbreviate_number          # the same file in the debug build of 2002
homm4 build --fast abbreviate_number        # compile src/game/abbreviate_number.cpp and score it
homm4 sema diff 0x00401450 --summary        # what still differs
```

`homm4 status functions --non-exact` lists what is not finished. For files that
you have not built it shows the scores of the last full build.
[Matching one function](docs/matching/README.md) goes through an example, and
the full method is in [AGENTS.md](AGENTS.md). The commands are those of
homm3-decomp wherever both projects have them.

## Where things are

| Folder | Contents |
| --- | --- |
| [src/game](src/game), [include/game](include/game) | The game |
| [vendor](vendor) | zlib 1.1.3, the library that the game contains and that has public source |
| [config](config/README.md) | Facts about the program, names, compiler flags and scores |
| [scripts/homm4](scripts/homm4) | The tools |
| [tools](tools) | Readers of the game's files in Rust, and the compiler tools |
| [flake.nix](flake.nix), [nix](nix) | The compilers and other programs, with our patches |

## Documentation

- [All pages](docs/README.md)
- [Match scores](docs/scores.md)
- [File formats](docs/formats/README.md)
- [How data flows through the tools](docs/tooling/data-flow.md)

## Pinned executables

The tools accept only these versions and check size and SHA-256, which are in
[config/project.toml](config/project.toml).

| File | Version | Compiler |
| --- | --- | --- |
| `heroes4.exe` | Complete 3.0, English, GOG, December 2002 | Visual C++ 6.0 SP5; zlib with SP3 |
| `heroes4.exe` | Complete 3.0, Traditional Chinese. Optional: a [second target](docs/matching/second-target.md) from another compiler. | Visual C++ 6.0 without a service pack |
| `heroes4.exe` | 1.1, Simplified Chinese. Optional. | Visual C++ 6.0 |

## License

The project's own source and tools are [CC0 1.0](LICENSE). Files with their
own notices, such as those in `vendor/`, keep their terms. The original
programs, the compilers and the game's data are not covered.

## Thanks

Most function names come from the linker map of a debug build of October 2002,
through [homm4-symbols](https://github.com/sushi-shi/homm4-symbols).
