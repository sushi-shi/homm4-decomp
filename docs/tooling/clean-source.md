# The source branch

`source-complete-3.0` is the C++ of the game for readers who do not know the executable: ordinary source without the marks of the
decompilation, with two builds of its own: the usual one, which tells LINK nothing, and the exact one, which ends with the
[exact link](../reference/exact-link.md) and gives the byte-identical executable. It follows the source branch of Heroes III, from its folders to the
names of its commands. `homm4 clean` makes it from this branch, and nobody edits it by hand: what is wrong there is put right here.

```sh
homm4 clean                                  # write build/clean and say what was left out
homm4 clean --sentences evidence             # list the sentences that one rule left out; without a name those of all rules
homm4 clean --verify                         # its exact build: compare every object and the image with ours, then with the original
homm4 clean --usual                          # its usual build, which has to link
homm4 clean --without-lines --verify         # the same check without the empty lines of the exact build: which files need them
homm4 clean --publish source-complete-3.0    # commit it on the local branch; nothing is pushed
```

```
 src/  include/  vendor/ ------- comments, claims, blank lines --+
 map-scripts/ ----------------- as it is ------------------------+
 units.toml  link-order.tsv  link.py  vendor.py --> CMakeLists --+--> build/clean/ --publish--> source-complete-3.0
 config/exact/*.tsv -------------------> cmake/exact-link/ ------+         |
 projects.py --------------------------> *.dsw, *.dsp -----------+         |
 docs/ --------------------------------> guide pages ------------+       verify --> build/clean-exact/
 scripts/homm4/clean/project/ ---------- as it is ---------------+
```

## What changes in the code

Only comments, the claims `VA(...)` and `DATA_AT(...)`, the include of `va.h` and the blank lines round them. For each file the command
compares the lines of code before and after, and stops if one differs. A `#line` stays: the number behind it stands in the program.

Comments go by rules, one sentence at a time ([comments.py](../../scripts/homm4/clean/comments.py)):

| Comment here | There |
| --- | --- |
| a paragraph that starts with `Evidence:` | goes |
| a sentence with an address, the debug build, another version, LINK, the inliner's tuples, a name that is ours | goes, or ends where that begins |
| `// SIZE(type, bytes)` | goes |
| `Dead in retail (never called)` and its like | `Never called`, `Never read`, `Unreachable`, `Unused`, `Redundant`, `Debug only` |
| `Retail bug:` | stays |
| `FLAGGED FOR CLEANUP (accepted for 100%): X. ...`, `Chosen for the match, not proven: X. ...` | `Ours, not proven: X.`, or without X if that is about the debug build |
| `FLAGGED FOR CLEANUP (a placeholder): X. ...`, `PLACEHOLDER (...): X. ...` | `A placeholder: X.` |
| `X is chosen, not proven: ...`, also behind `Evidence:` | `X is ours, not proven.` |

So a comment here keeps what the game does and what we know about it in different paragraphs, the second behind `Evidence:`. If a
sentence is missing there or makes no sense, divide the comment here; the rules need no exception for it. The command also stops when
one of our words or addresses is left, and when a link of a page leads to a file or a heading that is not there.

The pages of `docs/` are made from ours ([guide.py](../../scripts/homm4/clean/guide.py)), without addresses and witnesses, so that each
fact is written once. A new section goes over by itself. The command stops when one of our pages or a section named in `PAGES` is gone, or
when too few words of a page go over, and it names each page of ours that no page there is made from. The README, the page about the
exact build, `flake.nix`, the CMake files and the tools of the branch are in [project/](../../scripts/homm4/clean/project).

The branch has no figures of the match, so none can be old: `tools/compare.py` measures what the reader has built. A few sentences say
what is done and what is not. The command compares them with `config/match_baseline.tsv`, `config/exact/link_state.tsv` and the table
of [levers](../cleanup/levers.md), and stops when one is no longer so, also when a function that was exact falls or the exact link is no
longer the original (`CLAIMS` in [source.py](../../scripts/homm4/clean/source.py)).

## Libraries

Bink's and Miles's import libraries are made as here. SmartHeap and the one function of Miles that is not in its DLL are compiled
from our source, which goes over without its claims like the game's (`RECONSTRUCTED` in
[source.py](../../scripts/homm4/clean/source.py)); SmartHeap gets [a page of its own](../../scripts/homm4/clean/project/vendor/smartheap-6.01/README.md)
there. In the usual build the game's compiler takes both. The exact build has the compiler of each library: `heroes4_compiler()` in
`cmake/heroes4.cmake` names it, and `cmake/vc6-wine.py` puts it on drive C: under the name that it has with us, since the folder of
the headers is a part of what it reads. Miles' object gets the signature of the maker's compiler (`heroes4_sign()`), as `homm4 link`
writes it.

The dropped functions of GameSpy go into the objects of three C files right after the compiler, in `cmake/vc6-wine.py`. Both branches use
[placeholders.py](../../scripts/homm4/core/placeholders.py) for that, so they cannot differ.

## The exact build

It repeats what our build has and the sources do not show: folder names, the clock of each source, the C runtime of the linker,
some lines, and at its end the exact link.

The link is the one of `homm4 link --exact`, by the same code: [exact_link.py](../../scripts/homm4/core/exact_link.py) of the core
goes over as it is, as `tools/heroes4/exact_link.py`, and `cmake/vc6-wine.py` calls it where the game is linked. The four tables of
`config/exact` go over as `cmake/exact-link/`, with the columns that the link reads: the places in the original and the column `was`
stay here, and only `checksum.tsv` keeps its `rva`, since that is the number the link writes. The usual build has no part of this:
its LINK is the stock one and reads the objects as the compiler wrote them. After the link the exact build runs `tools/compare.py`,
which fails unless the program is the original as LINK wrote it and `heroes4-gog.exe` the original itself.

Before the link, clean files give almost the same code as ours, but in some objects in another order, for two reasons:

- Behind line 127 the compiler needs two bytes more for the number of a line. A clean file has fewer lines. This seldom matters: of 167
  units compiled without the empty lines only `compressed_filter` was different.
- That `precompiled.h` reads one file more, `va.h`, [changes two functions](../matching/README.md#the-precompiled-header), whatever the
  file contains. Its macros made a difference in 91 objects as long as one was called `DATA`; as `VA` and `DATA_AT` they make none.

`cmake/exact-lines.tsv` says where the exact build puts empty lines into its own copies of the files, and `#include "va.h"` into that of
`precompiled.h`. The usual build does without.

Which files need this is measured, not assumed. `homm4 clean --without-lines --verify` builds the tree without any of it and writes
`config/exact/clean-lines.tsv`: the files with such a line that a unit reads whose object came out as another one. From then on only
these files have rows, and a table without rows means that the exact build compiles the files as they are. As long as the table is
missing, every file with a line behind 127 gets its rows, 413 of them. On 27 December 2026 a sample said that none may be needed:
35 units compiled without the empty lines and without `va.h`, among them `compressed_filter` and the units of the two functions that
`va.h` moved, gave the same objects as ours. The table is written when all units have been asked.

`homm4 clean --verify` needs up-to-date objects (`homm4 build`) and compares the image with that of `homm4 link --exact` if that
was run after them; then it lets the branch's build run to its end, the comparison with the original. It leaves out
what LINK does not read: line numbers, which ours have from `/Zd`, the time in the header, and the numbers of the compiler's labels.
`homm4 clean --usual` builds the tree as a reader does without options, in `build/clean-usual`.

## Publishing

The sources of the campaign editor and its toolkit stay here until the editor is a whole program (`UNFINISHED` in
`scripts/homm4/clean/source.py`).

`--publish` wants a checkout without changes. It commits on top of the last commit of the branch and names the commit that the tree was
made from. It refuses a branch that is checked out or that has a commit of another origin. `source-complete-3.0` is the default
branch of the repository since 27 December 2026.

[`homm4 ripple export`](ripple.md#export) does the whole step: it runs `--publish`, lets both commands of the branch's README run on a
fresh clone (`nix run .#exact`, which has to give the original, and `nix run .`), searches the new commit and pushes it as a
fast-forward. From there `homm4 ripple merge engine` carries the export into `engine-complete-3.0`.
