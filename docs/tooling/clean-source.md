# The source branch

`source-complete-3.0` is the C++ of the game for readers who do not know the executable: ordinary source without the marks of the
decompilation, with a build of its own that gives the same program. It follows the source branch of Heroes III, from its folders to the
names of its commands. `homm4 clean` makes it from this branch, and nobody edits it by hand: what is wrong there is put right here.

```sh
homm4 clean                                  # write build/clean and say what was left out
homm4 clean --sentences evidence             # list the sentences that one rule left out; without a name those of all rules
homm4 clean --verify                         # build it and compare every object and the image with ours
homm4 clean --publish source-complete-3.0    # commit it on the local branch; nothing is pushed
```

```
 src/  include/  vendor/ ------- comments, claims, blank lines --+
 config/retail/imports/ ----------------> src/libraries/ --------+
 units.toml  link-order.tsv  link.py  vendor.py --> CMakeLists --+--> build/clean/ --publish--> source-complete-3.0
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
what is done and what is not. The command compares them with `config/match_baseline.tsv`, `config/link_state.tsv` and the table of
[levers](../cleanup/levers.md), and stops when one is no longer so, also when a function that was exact falls (`CLAIMS` in
[source.py](../../scripts/homm4/clean/source.py)).

## Libraries

Bink's and Miles's import libraries are made as here. SmartHeap and one function of Miles are not free. The usual build has two small
files for them, `src/libraries/smartheap.cpp` on top of the C runtime and `miles.cpp`. The exact build cuts them out of the reader's own
executable, by the tables of `cmake/stand-ins/`: places, names and relocations of the objects, without a byte of them. The
[reconstructed source of SmartHeap](../../vendor/smartheap-6.01/README.md) is not a part of the export yet. A function that LINK dropped has `-` for its place, and `tools/retail_inputs.py` writes it without code, as `homm4 link` does.
The dropped functions of GameSpy go into the objects of three C files right after the compiler, in `cmake/vc6-wine.py`. Both branches use
[placeholders.py](../../scripts/homm4/core/placeholders.py) for that, so they cannot differ.

## The exact build

It repeats what our build has and the sources do not show: folder names, the clock of each source, the C runtime of the linker, and
some lines. Clean files give almost the same code as ours, but in some objects in another order, for two reasons:

- Behind line 127 the compiler needs two bytes more for the number of a line. A clean file has fewer lines. This seldom matters: of 167
  units compiled without the empty lines only `compressed_filter` was different.
- That `precompiled.h` reads one file more, `va.h`, [changes two functions](../matching/README.md#the-precompiled-header), whatever the
  file contains. Its macros made a difference in 91 objects as long as one was called `DATA`; as `VA` and `DATA_AT` they make none.

`cmake/exact-lines.tsv` says where the exact build puts empty lines into its own copies of the files, and `#include "va.h"` into that of
`precompiled.h`. The usual build does without.

`homm4 clean --verify` needs up-to-date objects (`homm4 build`) and compares the image if `homm4 link` was run after them. It leaves out
what LINK does not read: line numbers, which ours have from `/Zd`, the time in the header, and the numbers of the compiler's labels.

## Publishing

`--publish` wants a checkout without changes. It commits on top of the last commit of the branch and names the commit that the tree was
made from. It refuses a branch that is checked out or that has a commit of another origin. `decomp-complete-3.0` stays the default
branch until the program is identical.
