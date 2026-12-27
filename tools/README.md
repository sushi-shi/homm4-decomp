# Heroes IV resource oracle

This workspace is an independent, safe Rust view of the formats of the game's files. It has the split of
homm3-decomp: small `no_std` crates for the formats, and a command-line tool with `std` for files, gzip, reports and PNG
output.

| Crate | Runtime boundary | Purpose |
| --- | --- | --- |
| `homm4-read` | `no_std`, no allocation, no dependencies | Read and write the numbers, strings and isometric rows of which every file is made |
| `homm4-h4r` | `no_std`, no allocation, only `homm4-read` | Read and write the directory of an archive, find its members, pack them as zlib 1.1.3 does |
| `homm4-image` | `no_std`, no allocation, only `homm4-read` | Read, write and draw bitmaps, layers, animations, actors, map objects, tiles and fonts |
| `homm4-resource` | `no_std`, no allocation, only `homm4-read` | Read and write the small kinds: tables, actors, battlefields, castles, obstacles, sounds, high scores |
| `homm4-map` | `no_std`, no allocation, only `homm4-read` | Read and write campaigns and maps, and the two files of the campaign editor; write scripts as text and back |
| `homm4-save` | `no_std`, no allocation, only `homm4-read` and `homm4-map` | Read and write saved games of the versions 12 to 58, and name every value in them |
| `homm4-oracle` | `std` | Open files, unpack gzip, run every reader over a folder, print members, compare saved games, draw PNG files |

The format crates contain no `unsafe` code. Their readers borrow the bytes, stop at the last byte that the game reads, and
return an error for everything that the game could not use. They were written from the code of the executable, not
translated from the C++ of `src/`, so that a mistake in one does not hide in the other.

The licence is [CC0 1.0](../LICENSE), but for the packer in `homm4-h4r`: `deflate.rs` and `block.rs` follow zlib 1.1.3 and keep
its licence, whose text stands in both. The crate says `CC0-1.0 AND Zlib`.

Two more things live here and are not part of the workspace: `parity/parity.cpp`, which runs the game's own readers over the
same files, and `vc6/`, C for looking into the compiler ([docs/vc6](../docs/vc6/README.md)): `shim.c` and `memory.c` stand in the place of its two
passes and tell what they do, and `heap.c` runs on our side and calculates the memory of the first one. The shell of `nix develop` has the `cc`
for it.

## Build

From the repository root, in the shell of `nix develop .#build`:

```sh
cd tools
cargo build --release
```

Without Rust, `nix build .#homm4-rust-tools` makes the same program. `nix flake check` runs the tests and the documentation too;
they need no file of the game.

## Corpus commands

The repository contains no data of the game. Point the tool at the folder `Data` of an installed game:

```sh
target/release/homm4-oracle census DATA                                      # every member through its reader
target/release/homm4-oracle census --kind font DATA                          # one kind
target/release/homm4-oracle list DATA/text.h4r                               # the members of an archive
target/release/homm4-oracle show DATA/text.h4r table.skills.h4d              # a member as text
target/release/homm4-oracle extract DATA/text.h4r table.skills.h4d skills.h4d
target/release/homm4-oracle dump DATA/heroes4.h4r terrain.grass.1.1.h4d grass.png
target/release/homm4-oracle scripts MAPS/Name.h4c > name.txt                 # the scripts of a campaign as text
target/release/homm4-oracle scripts --without-texts MAPS/Name.h4c            # only the logic; map-scripts/ is written like this
target/release/homm4-oracle compile name.txt New.h4c MAPS/Name.h4c           # the campaign with the scripts of a text
target/release/homm4-oracle scripts --check DATA MAPS                        # every script as text and back
target/release/homm4-oracle rebuild DATA MAPS                                # everything taken apart, put together and compared
target/release/homm4-oracle show Name.h4s | grep '^map.players'               # what a saved game says, one line for each value
target/release/homm4-oracle compare One.h4s Other.h4s                        # what is different in two saved games
target/release/homm4-oracle unpack DATA/text.h4r text                        # an archive as a new folder
target/release/homm4-oracle pack text New.h4r                                # the archive of such a folder
target/release/homm4-oracle repack DATA MAPS                                 # everything packed again and compared
target/release/homm4-oracle test-map Test.h4c                                # a small map of ours
```

[Scripts](../docs/formats/scripts.md) describes the text, and [a map for tests](../docs/tooling/test-map.md) the map.

`compare` prints `path: first | second` for each value, also for those in the packed parts of a saved game. An object keeps
its number, so it is found again wherever it stands. The game writes some values without setting them, and some times of
the clock; two saved games of the same play differ in them. `compare` only counts those, and with `--all` it prints them, too.

The exit code of every command is 0 if everything is well, 1 if a check found something, and 2 if the work could not be
done.

## Evidence boundary

A reader that accepts all files and ends at the last byte proves the layout. It does not prove what a field means: that comes
from the code that uses it. `homm4 parity DATA` compares the fields of both readers, line for line. Where the two differ,
the code of the executable decides.

[File formats](../docs/formats/README.md) lists every kind with its reader in the game.
