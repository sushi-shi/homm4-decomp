# homm4-decomp

> **Work in progress.** Every function of `heroes4.exe` has been matched. The
> finished file is not identical to the original yet.

C++ reconstruction of **Heroes of Might and Magic IV Complete**
(`heroes4.exe`, New World Computing, 2002), built with the original Visual C++
6.0 SP5 toolchain under Wine. The linker map of a debug build of October 2002
is the reference for names and source structure. Retail bytes are
authoritative. Supply your own executables.

**To read or build the game, use
[`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0).**

## Match status

<!-- match-score:start -->

**Windows `heroes4.exe`: 100.00% matched (MAX)**

- Functions exact: 23,570 / 23,570 (100.00%), 100.00% of the code by size
- Not solved: 8 of them are exact only through a [flagged lever](docs/cleanup/levers.md), source of ours that steers the compiler
- Linked executable: 17.07% of the file identical to the original at the same offsets (1,175,955 / 6,885,376 bytes; sizes differ: `.text`, `.data`), linked 2026-12-26 from 5a50e87b0
- Exact link: the same objects with [what only chance decided told to a copy of LINK](docs/reference/exact-link.md). Recovered structure goes into the source and shortens its tables (922 choices among equal functions, 16 checksums, 675 sections moved inside their objects, 7 marks of the type information): wrong bytes: 4 in `.text`, 9 in `.rdata`, linked 2026-12-26 from 5a50e87b0. 25,632 bytes of SmartHeap and Miles come out of the original here, too, and placeholders stand for GameSpy

<details><summary>Details</summary>

Weighted by size over 4,898,594 bytes of code. A function that is not exact counts with the part of it that is equal.

| Score | Functions exact | Weighted | Meaning                                        |
| :---- | --------------: | -------: | :--------------------------------------------- |
| CUR   |          23,569 |   99.99% | last measured score                            |
| MAX   |          23,570 |  100.00% | best result for each function's current source |

**Linked executable and the original** (linked 2026-12-26 from 5a50e87b0): each section byte for byte at the same file offset, so one
function that is too long or too short moves every byte behind it. The size in memory of `.data` includes `.bss`. The
original is taken as LINK wrote it: [config/retail/post-link-edits.tsv](config/retail/post-link-edits.tsv) lists what was
changed in the file later. GOG also wrote `.rsrc` anew; there the section of the disc copy counts, whose SHA-256 is known.

| Section    |       Identical bytes | Identical | Size in the file (original / ours) | Size in memory (original / ours) |
| :--------- | --------------------: | --------: | ---------------------------------: | -------------------------------: |
| headers    |         4,092 / 4,096 |    99.90% |                      4,096 / 4,096 |                                  |
| `.text`    |   317,633 / 5,697,536 |     5.57% |              5,697,536 / 5,697,536 |  5,694,194 / 5,694,226 (differs) |
| `.rdata`   |     766,889 / 876,544 |    87.49% |                  876,544 / 876,544 |                873,690 / 873,690 |
| `.data`    |      75,053 / 294,912 |    25.44% |                  294,912 / 294,912 |      587,557 / 587,525 (differs) |
| `.rsrc`    |       12,288 / 12,288 |   100.00% |                    12,288 / 12,288 |                  11,128 / 11,128 |
| whole file | 1,175,955 / 6,885,376 |    17.07% |              6,885,376 / 6,885,376 |                                  |

The same two programs with each function and variable laid beside the one of its name, wherever it stands. An address in it
is equal if it leads to a thing of the same name on both sides. A function that differs in one byte or one such address
counts as different with all its bytes. Unknown is what refers to something that has no name in the original, mostly in the
libraries. Type information without a name there is equal if all that it holds is, down to the names of the classes. What
nothing refers to counts as different. `homm4 link-diff --beside` lists all of it.

Stand-ins are not recovered and count as equal in neither table: code and data of SmartHeap and Miles that `homm4 link` cuts
out of the original ([config/retail/stand-ins.tsv](config/retail/stand-ins.tsv)). Seven small C files stand for GameSpy's library,
whose functions LINK dropped: its data, 2,876 bytes of `.bss`, the lengths of 47 functions, and the names of what they
called. What of this is proven, what only GameSpy's own kit shows and what is chosen stands in
[docs/cleanup/levers.md](docs/cleanup/levers.md#placeholders-of-the-link).

| Section  |              Equal |         Unknown |     Different |      Stand-ins |
| :------- | -----------------: | --------------: | ------------: | -------------: |
| `.text`  | 5,554,149 (97.54%) | 106,299 (1.86%) | 9,378 (0.16%) | 24,368 (0.42%) |
| `.rdata` |   863,628 (98.84%) |   8,634 (0.98%) | 1,280 (0.14%) |    148 (0.01%) |
| `.data`  |   277,790 (94.19%) |  15,264 (5.17%) |   742 (0.25%) |  1,116 (0.37%) |

| Module       | Units |       Functions exact MAX | Fuzzy MAX |
| :----------- | ----: | ------------------------: | --------: |
| `game`       |   643 | 23,512 / 23,512 (100.00%) |   100.00% |
| `zlib-1.1.3` |    13 |         58 / 58 (100.00%) |   100.00% |

Libraries (outside the scores):

| Library            | Functions | Code (B) | Where it comes from                                                  |
| :----------------- | --------: | -------: | :------------------------------------------------------------------- |
| C and C++ runtime  |       952 |  117,147 | linked from Visual C++'s own `LIBCMT.LIB` and `LIBCPMT.LIB`          |
| SmartHeap 6.01     |       141 |   23,281 | not on the compiler's disc: cut out of the program                   |
| Miles Sound System |         6 |       45 | one object, cut out of the program                                   |
| DirectX 8          |         2 |       12 | linked from the SDK's own `ddraw.lib`, `dsound.lib` and `dxguid.lib` |

The scores of each function are in [config/match_baseline.tsv](config/match_baseline.tsv).

</details>

<!-- match-score:end -->

## Branches

| Branch | Contents |
| --- | --- |
| `decomp-complete-3.0` | The reconstruction, its evidence and tools |
| [`source-complete-3.0`](https://github.com/sushi-shi/homm4-decomp/tree/source-complete-3.0) | The same source without the tools, [generated](docs/tooling/clean-source.md) from this branch |

The other branches will follow those of
[homm3-decomp](https://github.com/sushi-shi/homm3-decomp#branches): small
improvements to the source, and ports to other systems.

## Pinned executables

`heroes4.exe` of the English release is the target; the others are evidence and
optional. Supply your own copies; sizes and SHA-256 hashes are pinned in
[config/project.toml](config/project.toml).

- `heroes4.exe`: English Complete 3.0 from GOG (VC6 SP5, zlib with SP3, Dec 2002)
- `heroes4.exe`: Traditional Chinese Complete 3.0 (VC6 without a service pack), a [second target](docs/matching/second-target.md)
- `heroes4.exe`: Simplified Chinese 1.1 (VC6)
- `heroes4.exe`: English 2.2 (VC6 SP5). It tells `homm4 mac` what changed between the versions
- `Heroes 4.pef`: 2.2.2 for the Mac, PowerPC (CodeWarrior). It shows [helpers that it still calls](docs/matching/mac-program.md)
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
  [forms of 2002](docs/todos/debug-forms.md), the [leads](docs/todos/leads.md), the
  [reconstruction-debt checklist](docs/todos/reconstruction_debt.md) and the
  [source cleanup review](docs/cleanup/README.md)
- [File formats](docs/formats/README.md) and
  [how data flows through the tools](docs/tooling/data-flow.md)
- Contributor rules and the full method are in [AGENTS.md](AGENTS.md)

## License

The project's own source and tools are [CC0 1.0](LICENSE). Files with their
own notices, such as those in `vendor/`, keep their terms;
[vendor/README.md](vendor/README.md) says where each comes from. The original
programs, the compilers and the game's data are not covered.
