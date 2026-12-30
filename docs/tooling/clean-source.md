# The source branch

`source-complete-3.0` is the C++ of the game and of its campaign editor for readers who do not know the executables: ordinary source
without the marks of the decompilation, with two builds of its own for each: the usual one, which tells LINK nothing, and the exact one,
which ends with the [exact link](../reference/exact-link.md) and is there to give the byte-identical executable. It follows the source
branch of Heroes III, from its folders to the names of its commands. `homm4 clean` makes it from this branch, and nobody edits it by
hand: what is wrong there is put right here.

```sh
homm4 clean                                  # write build/clean and say what was left out
homm4 clean --sentences evidence             # list the sentences that one rule left out; without a name those of all rules
homm4 clean --verify                         # its exact build: compare every object and the image with ours, then with the original
homm4 clean --usual                          # its usual build, which has to link
homm4 clean --without-lines --verify         # the same check without the empty lines of the exact build: which files need them
homm4 clean --publish source-complete-3.0    # commit it on the local branch; nothing is pushed
homm4 --image editor clean --verify          # the same checks for the campaign editor: --verify, --usual, --without-lines --verify
```

```
 src/  include/  vendor/ ------- comments, claims, blank lines --+
 map-scripts/ ----------------- as it is ------------------------+
 units.toml  link-order.tsv  link.py  vendor.py --> CMakeLists --+--> build/clean/ --publish--> source-complete-3.0
 config/exact/*.tsv ----> cmake/exact-link/, names-in-front.tsv -+         |
 projects.py --------------------------> *.dsw, *.dsp -----------+         |
 units.editor.toml  the editor's link --> CMakeLists, tables ----+         |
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

## The campaign editor

It is a second program beside the game, with a target and a folder of its own: `src/campaign_editor/CMakeLists.txt`, and
`cmake/campaign_editor/` for the tables that the game has in `cmake/`. It needs the reader's `campaign_editor.exe` in both builds; a
reader who has only one of the two executables builds only that program. [editor.py](../../scripts/homm4/clean/editor.py) writes its part.
Every table is read for one image, so it runs as a process of the image `editor`, which `homm4 clean` starts.

It holds no list of units, libraries or options. It lets `homm4 --image editor link` prepare its files in a folder of its own
(`link.prepare`) and reads back what LINK would read, so a change of the link in [link.py](../../scripts/homm4/build/link.py) or
[stingray.py](../../scripts/homm4/build/stingray.py) goes over by itself:

| In the folder of the link | In the source branch |
| --- | --- |
| an object of `objdiff/base/` | its source, with the flags and the compiler of `config/units.editor.toml` |
| another object with a source in `src/campaign_editor` | the source, with the flags of `link.compile_c` |
| a library of our units | a library target of the same units |
| a library or object of anything else | cut out of the reader's executable, by three tables |
| a name that is not there | a library of Visual C++ |

The last but one is [Objective Toolkit with its Foundation Library](../reference/editor-libraries.md#linking-the-stingray-libraries).
`homm4.build.stingray` finds the parts with the whole apparatus of the comparison, which does not go over. What it hands to LINK does: the
places and sizes of the sections, the names in their order, and each field that LINK fills in. The command looks for the bytes of
each section in the executable, writes the place, and stops if they are not there, so no byte of the original can come into a table. Then
it makes the libraries again from the tables with [cut.py](../../scripts/homm4/core/cut.py), which goes over as
`tools/heroes4/cut.py`, and compares them with those that our link reads. This is why `homm4 clean` needs the objects of the
editor, `homm4 --image editor build`: they say which names of the toolkit the program needs.

The [headers of the Toolkit](../reference/editor-libraries.md#the-toolkits-headers) go over no more than they stand here: as their addresses, commits and
checksum (`headers` in `tools/heroes4/project.py`) and as the code that fetches them, [fetched.py](../../scripts/homm4/core/fetched.py), which is
`tools/heroes4/fetched.py` there. CMake runs `tools/editor_headers.py` when it configures the editor, so a reader brings nothing but git and a network, or a folder with
the headers (`HOMM4_EDITOR_HEADERS`). `homm4 --image editor clean` gives its builds the staged ones of this checkout.

In the exact build the shared sources stand in `C:\Work\campaign_editor`, without the game's precompiled header, and MFC's folder
follows that of the compiler. `cmake/vc6-wine.py` knows both programs (`PROGRAMS`).

## The exact build

It repeats what our build has and the sources do not show: folder names, the clock of each source, the C runtime of the linker,
some lines, the number of names in front, and at its end the exact link.

The units of `config/exact/names-in-front.tsv` are compiled there by [the copy of the compiler that counts more names in front of
them](../reference/names-in-front.md), by the same code: `names_in_front.py` of the core goes over as `tools/heroes4/names_in_front.py`, the table as
`cmake/names-in-front.tsv`, that of the campaign editor as `cmake/campaign_editor/names-in-front.tsv`, and `counting()` in `cmake/vc6-wine.py` asks them for each
source. The usual build has no part of it, so the functions in the column `turns` are not the original's there. `docs/exact-build.md` of the
branch says how many these are; the command writes the number (`filled` in [build_files.py](../../scripts/homm4/clean/build_files.py)).

The link is the one of `homm4 link --exact`, by the same code: [exact_link.py](../../scripts/homm4/core/exact_link.py) of the core
goes over as it is, as `tools/heroes4/exact_link.py`, and `cmake/vc6-wine.py` calls it where the game is linked. The tables of
`config/exact` go over as `cmake/exact-link/`, with the columns that the link reads: the places in the original and the column `was`
stay here, and only `checksum.tsv` keeps its `rva`, since that is the number the link writes, and `bss.tsv` its `was`, by which the link
sees that a table is older than the objects. The usual build has no part of this:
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

The campaign editor has a table of its own, `config/exact/editor/clean-lines.tsv`, and there the lines matter: measured on 29 December
2026, 105 of its 342 objects are other ones without them, nearly all only in the order of their sections. Its sources read MFC's headers
and have no precompiled header. The table is not committed while the editor's sources change: a file that begins to need its lines would
be missing in it, and the exact build would differ without a word about the reason. So every file gets its lines, and
`homm4 --image editor clean --without-lines --verify` is a step for the end.

`homm4 clean --verify` needs up-to-date objects (`homm4 build`) and compares the image with that of `homm4 link --exact` if that
was run after them; then it lets the branch's build run to its end, the comparison with the original. It leaves out
what LINK does not read: line numbers, which ours have from `/Zd`, the time in the header, and the numbers of the compiler's labels.
With `--image editor` it is the editor's objects, its `link --exact` and its original. That build is given `campaign_editor.exe` alone.
`homm4 clean --usual` builds the tree as a reader does without options, in `build/clean-usual`.

## Publishing

`--publish` wants a checkout without changes. It commits on top of the last commit of the branch and names the commit that the tree was
made from. It refuses a branch that is checked out or that has a commit of another origin. `source-complete-3.0` is the default
branch of the repository since 27 December 2026.

[`homm4 ripple export`](ripple.md#export) does the whole step: it runs `--publish`, lets both commands of the branch's README run on a
fresh clone for each program (`nix run .#exact`, which has to give the original, and `nix run .`), searches the new commit and pushes it as a
fast-forward. From there `homm4 ripple merge engine` carries the export into `engine-complete-3.0`.
