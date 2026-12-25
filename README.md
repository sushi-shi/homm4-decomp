# homm4-decomp

> **Work in progress.** Nearly every function of `heroes4.exe` matches; the
> remaining functions, the data and the link are being reconstructed.

C++ reconstruction of **Heroes of Might and Magic IV Complete**
(`heroes4.exe`, New World Computing, 2002), built with the original Visual C++
6.0 SP5 toolchain under Wine. The linker map of a debug build of October 2002
is the reference for names and source structure. Retail bytes are
authoritative. Supply your own executables.

## Match status

<!-- match-score:start -->

**Windows `heroes4.exe`: 99.99% matched (MAX)**

- Functions exact: 23,566 / 23,570 (99.98%), 99.71% of the code by size
- Linked executable: 16.79% of the file identical to the original at the same offsets (1,156,161 / 6,885,376 bytes; sizes differ: `.text`, `.rdata`, `.data`), linked 2026-12-25

<details><summary>Details</summary>

Weighted by size over 4,898,594 bytes of code. A function that is not exact counts with the part of it that is equal.

| Score | Functions exact | Weighted | Meaning                                        |
| :---- | --------------: | -------: | :--------------------------------------------- |
| CUR   |          23,558 |   99.99% | last measured score                            |
| MAX   |          23,566 |   99.99% | best result for each function's current source |

**Linked executable and the original** (linked 2026-12-25): each section byte for byte at the same file offset, so one
function that is too long or too short moves every byte behind it. The size in memory of `.data` includes `.bss`. The
original is taken as LINK wrote it: [config/retail/post-link-edits.tsv](config/retail/post-link-edits.tsv) lists what was
changed in the file later. GOG also wrote `.rsrc` anew; there the section of the disc copy counts, whose SHA-256 is known.

| Section    |       Identical bytes | Identical | Size in the file (original / ours) | Size in memory (original / ours) |
| :--------- | --------------------: | --------: | ---------------------------------: | -------------------------------: |
| headers    |         3,761 / 4,096 |    91.82% |                      4,096 / 4,096 |                                  |
| `.text`    |   243,806 / 5,697,536 |     4.27% |              5,697,536 / 5,697,536 |  5,694,194 / 5,694,210 (differs) |
| `.rdata`   |     770,134 / 876,544 |    87.86% |                  876,544 / 876,544 |      873,721 / 873,690 (differs) |
| `.data`    |     134,777 / 294,912 |    45.70% |                  294,912 / 294,912 |      587,557 / 584,677 (differs) |
| `.rsrc`    |        3,683 / 12,288 |    29.97% |                    12,288 / 12,288 |                  11,128 / 11,128 |
| whole file | 1,156,161 / 6,885,376 |    16.79% |              6,885,376 / 6,885,376 |                                  |

The same two programs with each function and variable laid beside the one of its name, wherever it stands. An address in it
is equal if it leads to a thing of the same name on both sides. A function that differs in one byte or one such address
counts as different with all its bytes. Unknown is what refers to something that has no name in the original, mostly in the
libraries. Type information without a name there is equal if all that it holds is, down to the names of the classes. What
nothing refers to counts as different. `homm4 link-diff --beside` lists all of it.

Stand-ins are not recovered and count as equal in neither table: code and data of SmartHeap and Miles that `homm4 link` cuts
out of the original ([config/retail/stand-ins.tsv](config/retail/stand-ins.tsv)). One more object holds no code and no data. It
only names five functions of the C runtime that missing C files of GameSpy called.

| Section  |              Equal |         Unknown |      Different |      Stand-ins |
| :------- | -----------------: | --------------: | -------------: | -------------: |
| `.text`  | 5,515,897 (96.86%) | 113,056 (1.98%) | 40,884 (0.71%) | 24,357 (0.42%) |
| `.rdata` |   833,826 (95.43%) |  32,050 (3.66%) |  7,697 (0.88%) |    148 (0.01%) |
| `.data`  |   277,648 (94.14%) |  15,278 (5.18%) |    882 (0.29%) |  1,104 (0.37%) |

Known gaps: data of the original for which we have no variable, listed in
[config/retail/gaps.tsv](config/retail/gaps.tsv). Nothing is put in their place.

| Address    | Section | Bytes | Between                                     | What it seems to be                                                                                    |
| :--------- | :------ | ----: | :------------------------------------------ | :----------------------------------------------------------------------------------------------------- |
| `0xa49630` | `.data` |     4 | `the runtime's tables`, `abbreviate_number` | a C file in front of all others: every version has one C object that is not GameSpy's                  |
| `0xa81d80` | `.data` |     4 | `skill_set`, `sorted_clip_list`             | a second C file, which stands between the two in the alphabet: Complete has one C object more than 2.2 |
| `0xad255c` | `.bss`  | 2,876 | `windows_game`, `haw32m`                    | the GameSpy library                                                                                    |

| Module       | Units |      Functions exact MAX | Fuzzy MAX |
| :----------- | ----: | -----------------------: | --------: |
| `game`       |   643 | 23,508 / 23,512 (99.98%) |    99.99% |
| `zlib-1.1.3` |    13 |        58 / 58 (100.00%) |   100.00% |

Libraries (outside the scores):

| Library            | Functions | Code (B) | Where it comes from                                                  |
| :----------------- | --------: | -------: | :------------------------------------------------------------------- |
| C and C++ runtime  |       952 |  117,147 | linked from Visual C++'s own `LIBCMT.LIB` and `LIBCPMT.LIB`          |
| SmartHeap 6.01     |       142 |   23,281 | not on the compiler's disc: cut out of the program                   |
| Miles Sound System |         6 |       45 | one object, cut out of the program                                   |
| DirectX 8          |         2 |       12 | linked from the SDK's own `ddraw.lib`, `dsound.lib` and `dxguid.lib` |

The scores of each function are in [config/match_baseline.tsv](config/match_baseline.tsv).

</details>

<!-- match-score:end -->

## Branches

```text
decomp-complete-3.0 (you are here)
```

- [`decomp-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0#branches) — Complete 3.0 `heroes4.exe` (Dec 2002), VC6 SP5

The other branches will follow those of
[homm3-decomp](https://github.com/sushi-shi/homm3-decomp#branches): the same
source without the tools, small improvements to it, and ports to other systems.

## Pinned executables

`heroes4.exe` of the English release is the target; the others are evidence and
optional. Supply your own copies; sizes and SHA-256 hashes are pinned in
[config/project.toml](config/project.toml).

- `heroes4.exe`: English Complete 3.0 from GOG (VC6 SP5, zlib with SP3, Dec 2002)
- `heroes4.exe`: Traditional Chinese Complete 3.0 (VC6 without a service pack), a [second target](docs/matching/second-target.md)
- `heroes4.exe`: Simplified Chinese 1.1 (VC6)
- `campaign_editor.exe`: the editor of Complete 3.0 from GOG (VC6 SP5), which has
  [functions that the game dropped](docs/matching/second-target.md#the-campaign-editor-of-complete)

## Quickstart

With [Nix](https://nixos.org/download) flakes enabled and the English
executable, run from the repository root. `homm4 init` verifies the input and
both compilers and sets up Wine; `homm4 build --fast` compiles one source file
and compares it. The project does not yet produce a playable game.

```sh
nix develop .#build
HOMM4_EXE=/absolute/path/to/heroes4.exe homm4 init
homm4 build --fast abbreviate_number
```

The first `nix develop` downloads the original compilers from this
repository's [releases](https://github.com/sushi-shi/homm4-decomp/releases).
Retail inputs, the toolchain, Wine state and generated reports stay in ignored
`build/`. `homm4 build` alone compiles everything and runs the checks; it
refuses to start for now, because [matching comes first](AGENTS.md#the-order-of-the-work).

## Improve a function

Pick a function whose MAX is below 100%, read the retail assembly and what the
debug build shows, edit the C++, and rebuild its unit. The example uses
`0x00401450` from `src/game/abbreviate_number.cpp`:

```sh
homm4 status functions --non-exact
homm4 sema find abbreviate                  # addresses by name
homm4 sema read 0x00401450                  # the original machine code in short form
homm4 sema shape abbreviate_number          # the same file in the debug build of 2002
homm4 build --fast abbreviate_number
homm4 sema diff 0x00401450 --summary        # what still differs
```

[Matching one function](docs/matching/README.md) goes through an example. The
commands are those of homm3-decomp wherever both projects have them.

## Documentation

- [Documentation index](docs/README.md), the
  [open functions](docs/todos/open-functions.md), the
  [reconstruction-debt checklist](docs/todos/reconstruction_debt.md) and the
  [source cleanup review](docs/cleanup/README.md)
- [File formats](docs/formats/README.md) and
  [how data flows through the tools](docs/tooling/data-flow.md)
- Contributor rules and the full method are in [AGENTS.md](AGENTS.md)
| `heroes4.exe` | 2.2, English. Optional: tells `homm4 mac` what changed between the versions. | Visual C++ 6.0 SP5 |
| `Heroes 4.pef` | 2.2.2 for the Mac, PowerPC. Optional: shows [helpers that it still calls](docs/matching/mac-program.md). | CodeWarrior |

## License

The project's own source and tools are [CC0 1.0](LICENSE). Files with their
own notices, such as those in `vendor/`, keep their terms;
[vendor/README.md](vendor/README.md) says where each comes from. The original
programs, the compilers and the game's data are not covered.
