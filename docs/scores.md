# Match scores

[Documentation](README.md)

How much of the original program the source reproduces. `homm4 status update` writes the figures.

- **CUR** is the score of the last build.
- **MAX** is the best score of a function's present source. It can be higher than CUR, because the compiler's output for one
  function also depends on the code around it.
- **Linked executable** is what the stock linker makes of our objects. **Exact link** is the same link with
  [a table of what only chance decided in the original](reference/exact-link.md): it gives the original file.

## Heroes IV Complete

<!-- match-score:start -->

**Windows `heroes4.exe`: 100.00% matched (MAX)**

- Functions exact: 23,711 / 23,711 (100.00%), 100.00% of the code by size
- Not solved: 4 of them are exact only through a [flagged lever](cleanup/levers.md), source of ours that steers the compiler
- Linked executable: 16.26% of the file identical to the original at the same offsets (1,119,771 / 6,885,376 bytes; sizes differ: `.text`, `.data`), linked 2026-12-27 from 3bb329b45
- Exact link: the same objects with [what only chance decided told to a copy of LINK](reference/exact-link.md). Recovered structure goes into the source and shortens its tables (498 choices among equal functions, 16 checksums, 418 blocks of sections moved inside their objects, 14 marks of the type information): no byte is wrong, linked 2026-12-27 from 3bb329b45

<details><summary>Details</summary>

Weighted by size over 4,921,875 bytes of code. A function that is not exact counts with the part of it that is equal.

| Score | Functions exact | Weighted | Meaning                                        |
| :---- | --------------: | -------: | :--------------------------------------------- |
| CUR   |          23,711 |  100.00% | last measured score                            |
| MAX   |          23,711 |  100.00% | best result for each function's current source |

**Linked executable and the original** (linked 2026-12-27 from 3bb329b45): each section byte for byte at the same file offset, so one
function that is too long or too short moves every byte behind it. The size in memory of `.data` includes `.bss`. The
original is taken as LINK wrote it: [config/retail/post-link-edits.tsv](../config/retail/post-link-edits.tsv) lists what was
changed in the file later. GOG also wrote `.rsrc` anew; there the section of the disc copy counts, whose SHA-256 is known.

| Section    |       Identical bytes | Identical | Size in the file (original / ours) | Size in memory (original / ours) |
| :--------- | --------------------: | --------: | ---------------------------------: | -------------------------------: |
| headers    |         4,092 / 4,096 |    99.90% |                      4,096 / 4,096 |                                  |
| `.text`    |   264,955 / 5,697,536 |     4.65% |              5,697,536 / 5,697,536 |  5,694,194 / 5,694,242 (differs) |
| `.rdata`   |     762,682 / 876,544 |    87.01% |                  876,544 / 876,544 |                873,690 / 873,690 |
| `.data`    |      75,754 / 294,912 |    25.68% |                  294,912 / 294,912 |      587,557 / 587,525 (differs) |
| `.rsrc`    |       12,288 / 12,288 |   100.00% |                    12,288 / 12,288 |                  11,128 / 11,128 |
| whole file | 1,119,771 / 6,885,376 |    16.26% |              6,885,376 / 6,885,376 |                                  |

The same two programs with each function and variable laid beside the one of its name, wherever it stands. An address in it
is equal if it leads to a thing of the same name on both sides. A function that differs in one byte or one such address
counts as different with all its bytes. Unknown is what refers to something that has no name in the original, mostly in the
libraries. Type information without a name there is equal if all that it holds is, down to the names of the classes. What
nothing refers to counts as different. `homm4 link-diff --beside` lists all of it.

Nothing of the program is copied from the original. Seven small C files stand for GameSpy's library,
whose functions LINK dropped: its data, 2,876 bytes of `.bss`, the lengths of 47 functions, and the names of what they
called. What of this is proven, what only GameSpy's own kit shows and what is chosen stands in
[levers.md](cleanup/levers.md#placeholders-of-the-link).

| Section  |              Equal |         Unknown |     Different |
| :------- | -----------------: | --------------: | ------------: |
| `.text`  | 5,580,734 (98.00%) | 106,314 (1.86%) | 7,146 (0.12%) |
| `.rdata` |   863,953 (98.88%) |   8,634 (0.98%) | 1,103 (0.12%) |
| `.data`  |   278,902 (94.57%) |  15,264 (5.17%) |   746 (0.25%) |

| Module           | Units |       Functions exact MAX | Fuzzy MAX |
| :--------------- | ----: | ------------------------: | --------: |
| `game`           |   643 | 23,512 / 23,512 (100.00%) |   100.00% |
| `smartheap-6.01` |    14 |       141 / 141 (100.00%) |   100.00% |
| `zlib-1.1.3`     |    13 |         58 / 58 (100.00%) |   100.00% |

Libraries (outside the scores):

| Library            | Functions | Code (B) | Where it comes from                                                                 |
| :----------------- | --------: | -------: | :---------------------------------------------------------------------------------- |
| C and C++ runtime  |       952 |  117,147 | linked from Visual C++'s own `LIBCMT.LIB` and `LIBCPMT.LIB`                         |
| Miles Sound System |         3 |       27 | [reconstructed](../vendor/miles-6.1c/README.md), but for the jumps into `Mss32.dll` |
| Windows            |         3 |       18 | linked from Visual C++'s own `VERSION.LIB`                                          |
| DirectX 8          |         2 |       12 | linked from the SDK's own `ddraw.lib`, `dsound.lib` and `dxguid.lib`                |

The scores of each function are in [config/match_baseline.tsv](../config/match_baseline.tsv).

</details>

<!-- match-score:end -->
