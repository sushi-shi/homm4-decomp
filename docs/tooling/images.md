# Images: more than one program

The repository rebuilds the game, `heroes4.exe`, and the campaign editor, `campaign_editor.exe`, which was compiled from the same
sources and its own. Each program is an **image**. The game is the default image, `game`. Another image is a row of `[inputs]` in
`config/project.toml` with `image = "KEY"`:

```sh
homm4 --image editor init --exe /path/to/campaign_editor.exe
homm4 --image editor build --fast listbox_with_delete_handler
homm4 --image editor sema diff 0x005cb000 --summary
homm4 --image editor status functions --unit listbox_with_delete_handler
```

`--image KEY` stands in front of the command. It sets `HOMM4_IMAGE`, which every step of the build inherits (`homm4.core.image`).
The game is the default for a single command. A full `homm4 build` without a selection runs all images.
The commands that know another image are `init`, `configure`, `build`, `status`, `sema`, `vc6`, `cc`, `claims`,
`model`, `delink`, `normalize`, `report`, `census`, `link-view`, `placements`, `library-objects`, `debt`, `name-review`, `enums`, `names-in-front`, `null-constants`, `defaults`,
`claim-comments` and `clean`, of which only the [checks](clean-source.md) are for one image.
The `sema` commands `diff`, `disasm`, `read`, `find`, `xref` and `rva` show unclaimed functions
with their names and evidence tiers from `config/symbols/<image>/`. The other views use the game's
debug build. Use `vc6 predict-inline`, `states`, `flow` and `registers` for the editor's functions.
The compiler tables for `costs`, `symbols` and `check` belong to the game.

`homm4 second-target --editor` remains a [game research command](../matching/second-target.md#the-campaign-editor-of-complete).
It looks for shared code that the game's linker discarded. Choose `--image editor` for work
on the editor itself.

| Image | Program | Flags of its own objects |
| --- | --- | --- |
| `game` | `heroes4.exe` of Complete 3.0 | `/O2 /Ob2 /GX /GR /MT`, precompiled header |
| `editor` | `campaign_editor.exe` of Complete 3.0 | `/O2 /Ob2 /GX /GR /MT /Gr`, no precompiled header in the sources it shares with the game |

## Choosing what to build

The editor can be the only installed program. Its `init` takes `--exe FILE`,
`$HOMM4_EDITOR_EXE` or the previously staged copy in that order. It checks the
size and SHA-256 in [project.toml](../../config/project.toml) and tries the
editor's compiler. The VC6 SP5 toolchain includes MFC. To set up both images,
give `homm4 init` the game with `--exe` and the editor with `--editor-exe`.
`homm4 worktree new` takes the editor from `$HOMM4_EDITOR_EXE` or the staged
copy and configures a separate graph for it.

Use `--fast` for work on a function. It compares the named units in one image
and leaves the ledgers alone. When editing a shared file, compare both versions
of the affected unit.

```sh
homm4 --image game build --fast terrain
homm4 --image editor build --fast terrain
```

For a full comparison choose one of the following commands.

| Command | Programs |
| --- | --- |
| `homm4 build` | Game, then each pinned editor in a separate process |
| `homm4 build --skip-image editor` | Game, naming the skipped editor in the summary |
| `homm4 --image game build` | Game alone |
| `homm4 --image editor build` | Editor alone |

The full build checks all selected inputs before compiling the game. A missing
or incorrect executable stops it. A failure in either image fails the command.
Each editor build compiles the objects, reads the source claims, checks the
placements table and then compares the functions. Use `--write-placements` on
a full build to refresh that table instead of checking it. None of these
commands banks scores. Linking is a separate step.

To run those stages separately, use the graph in the editor's own directory.
`objects` stops after compilation. `placements-inputs` also makes the editor's
claims and the view of its executable needed by `placements`.

```sh
homm4 --image editor configure
ninja -f build/editor/build.ninja -j6 placements-inputs
homm4 --image editor placements --check
ninja -f build/editor/build.ninja -j6 all
homm4 --image editor status check
homm4 --image editor status update --write-readme
```

## Linking the editor

Start with the complete English 3.0 executable specified in [config/project.toml](../../config/project.toml).
Keep that input separate from the build outputs. No copy of `heroes4.exe` is needed for these commands.

```sh
homm4 --image editor init --exe /path/to/campaign_editor.exe
homm4 --image editor build
homm4 --image editor link
homm4 --image editor link-diff
```

`init` also fetches the [headers of Objective Toolkit](../reference/editor-libraries.md#the-toolkits-headers), which `stdafx.h` reads, from public
repositories, or takes them from `--headers FOLDER`. They are the vendor's and stay in `build/`.

`link` uses the objects of the last build. If it lists stale objects, rebuild those units
before comparing. It archives the compiled zlib, HTML Help and SmartHeap objects and uses
the SDK's static MFC, C and C++ libraries. It also reads the selected executable to supply
[Objective Toolkit and Foundation](../reference/editor-libraries.md#linking-the-stingray-libraries).
These inputs are local to the Windows rebuild. The portable editor on `new-world` uses the
shared dialog implementation instead.

The command compiles `src/campaign_editor/campaign_editor.rc`, including the Toolkit scripts.
It takes icons, bitmaps, cursors and the type library from the original, then checks the
contents and order of all 357 resources. Use `homm4 --image editor link --resources` to
repeat just that step.
`link --order` writes `config/retail/editor/library-order.tsv`, the library objects in the order in which the last link
loaded them. The census and `library-objects` read the original's libraries by it, so write it again when the inputs of
the libraries change.

LINK writes `campaign_editor.exe` and `campaign_editor.map` in `build/editor/link/`.
The response file records the inputs. `unresolved.tsv` lists any missing symbols.
The normal link fails on unresolved symbols. Use `--force` only to diagnose a partial link.

`link-diff` compares sections, imports, object order and the lengths of functions.
A unit name restricts the report to that unit. Use `--beside` to compare corresponding
functions and data despite changes in their positions. `--write` records both measures
in `config/link_state.editor.tsv`. Equal section starts, equal file size and even an
exact function comparison leave the linked bytes to be checked. The game's `--exact`
tables only apply to the game.

## Where an image keeps its state

| What | Game | Another image |
| --- | --- | --- |
| Tables of the program | `config/retail/` | `config/retail/<image>/` |
| Imported names | `config/symbols/` | `config/symbols/<image>/` |
| Source reviews | `config/reviews/` | `config/reviews/<image>/` |
| Units and flags | `config/units.toml` | `config/units.<image>.toml` |
| Ledger of the scores | `config/match_baseline.tsv` | `config/match_baseline.<image>.tsv` |
| State of the link | `config/link_state.tsv` | `config/link_state.<image>.tsv` |
| What the build makes | `build/{gen,objdiff,delink,pdb,link,debug,vc6}` | `build/<image>/{gen,objdiff,delink,pdb,link,debug,vc6}` |
| Published scores | `docs/scores.md` | `<image>-match-score` block in `README.md` |
| Graph of the build | `build.ninja`, `build/fast.ninja` | `build/<image>/build.ninja`, `build/<image>/fast.ninja` |
| Folder that the compiler sees | `C:\Work\game` | the `folder` of its row: `C:\Work\campaign_editor` |

The compilers, the Wine prefix and the programs under `build/orig/` are shared. `homm4.core.image.path()` turns a path of the
game into the one of the selected image, and returns it unchanged for the game. A table that somebody keeps by hand or imports
(`names.tsv`, `unit-names.tsv`, `folds.tsv`, `post-link-edits.tsv`, `source-times.tsv`, the tables of `config/symbols/`) may be
absent in another image and is then empty. `homm4 --image editor status update` writes
the editor's ledger alone. Add `--write-readme` to update the editor's block as well. The game's
score and open-function pages stay unchanged.

## Sources

One fact stands in one place. A source that both programs compile is one file, in `src/game` or `include/game`, and is compiled
twice: `config/units.editor.toml` names it again, with the editor's flags. Its `VA` and `DATA_AT` lines are the game's and are
not read for the editor. The editor's own sources stand in `src/campaign_editor` and `include/campaign_editor`, the name of the
folder that its makers compiled in. A plain `VA` there is the editor's address. VC6 sees the four folders as one.
When both programs have a file of the same name, such as `mini_map_window.h`, the editor uses its own copy.

## Reviewing sources

```sh
homm4 --image game debt --unread
homm4 --image editor debt --unread
homm4 --image editor debt patrol_info_pane --sites "enum kept as int"
homm4 --image game null-constants --errors
homm4 --image editor null-constants --errors
homm4 --image editor defaults patrol_info_pane
homm4 --image editor claim-comments
homm4 --image editor name-review
homm4 --image editor enums
```

The editor reports and edits only its own sources and headers. The type checks also read shared declarations. Review shared files
with the game and build their consumers in both images. The [editor review](../cleanup/editor.md) counts a source
once even if several objects compile it. The two questions that need the game's debug map are absent. An editor
`debt --write-readme` writes `docs/todos/reconstruction_debt.editor.md`. The [pointer check](../cleanup/null-constants.md)
also reads assertions and can apply reviewed conversions with `--fix`.

## Where a shared source stands in the editor

No map of the editor is known, so nothing lists its names. `homm4 --image editor placements --write` derives
`config/retail/editor/placements.tsv` from the census and from our objects, compiled with the editor's flags. It does LINK's work
backwards:

| Evidence | What it means |
| --- | --- |
| `claim` | A function of the editor's own sources stands where its `VA` line or `names.tsv` says. It has no row; what it refers to has. |
| `body` | Outside of its relocated fields the function has the bytes of exactly one function of the editor. A function that only its unit can define is looked for in the unit's stretch of `link-order.tsv` alone, an inline function or a copy of a template in the whole program. Among ordinary functions of one unit with the same bytes, prefer those whose references agree with one another, with unambiguous bodies of the unit and with the bytes of local constant tables. |
| `table` | The initializers of a unit stand in the editor's table of initializers in the order of our object. |
| `name` | The editor's table of imported names has the name at an address where our function has the editor's bytes. It counts as one voice. |
| `referent` | A field of a placed piece refers to the name: the editor's bytes in that field give the address. Every field has one voice, and a place needs more voices than any other. Only a piece whose other bytes the editor has is asked. |

The claims of a shared source take their addresses from this table, and the model names from it what no claim names. Several of
our names at one address are a function that LINK folded: the first is the name, the others are folds. A name that would have two
addresses has none.

For a targeted change, build the units, write the table with `homm4 --image editor placements --write`, then build those units again.
In a checkout that has not compiled every
unit, `--write` lays its rows over the table and removes none; the whole table is written where all objects are. At a conflict of
a merge take either side and write it again. Read the scores with this in mind: a
variable that a single field refers to has its address from that field, so the field cannot differ. A function is compared byte
for byte wherever it was placed.

A function of a shared source that only the editor has, or that it compiled from another text, gets a row in
`config/retail/editor/placements-by-hand.tsv` (`rva size kind name unit`), which goes before the derived table. `include/game/va.h` is read by every unit of the game, so it gets no macro for this.

## A unit of the editor's own

`listbox_with_delete_handler` is the example: one source, one header, three functions.

1. The object has a row in `config/retail/editor/link-order.tsv`; its name is the unit's name.
2. The source goes to `src/campaign_editor/<unit>.cpp`, its header to `include/campaign_editor/`. A source that needs MFC begins
   with `#include "stdafx.h"`, for MFC's headers, `<string>` and `va.h`. One that needs none, as the editor's objects, events and
   scripts, begins with `#include "va.h"`: [its numbers say so](../vc6/counters.md#a-unit-with-mfc-and-one-without). In `main_frame`, the global
   `bad_cast` constructors put `<typeinfo.h>` ahead of `stdafx.h`. Headers of the game are included by their bare names,
   `#include "handler.h"`: the compiler sees all four folders as one.
3. A row in `config/units.editor.toml`, in the alphabet: `unit`, `source` and `flags = "editor_own_o2_ob2_mt_gx_gr"`. These are
   the flags of the shared game units, including `/Gr` and no precompiled header. The compiler-specific
   `toolchain_includes.msvc6-sp5` entry finds MFC. SmartHeap's VC5 and zlib's VC6 SP3 use their own headers.
4. Above each function stands `VA(0x005cb000, 0x27)`: address and size in the editor, as
   `config/retail/editor/functions.tsv` has them. A function that a macro of MFC writes cannot carry a line, `GetMessageMap` of
   `BEGIN_MESSAGE_MAP`: it gets a row in `config/retail/editor/names.tsv` (`rva kind unit name`, the name as the compiler
   decorates it; the build's `extra` findings spell it).
5. `homm4 --image editor build --fast <unit>` compiles and compares. `unnamed: ... has no address` are the things the functions
   refer to: `homm4 --image editor placements --write` names them from the functions that are claimed and exact (functions of
   MFC, `messageMap`, variables), then the build again.

6. Two things that no line of the source can say go into tables of `config/retail/editor/`, kept by hand:
   - `numbers.tsv` (`site_rva value why`): a field whose number only looks like an address, a grey `0x808080` where a variable
     of the editor stands at `0x808080`. The census takes it for an address, so the function could never be equal. The build
     reads the table at once.
   - `names.tsv` also names the functions that the compiler numbers, `_$E206` for the destructor of a static local, with the
     unit in its third column. The number moves when a header changes; the build says so then.

What is chosen and not proven says so in the files: the name `stdafx.h` and what it includes.
That no source of the editor reads it precompiled is proven: `config/units.editor.toml` says by what.

[What is open](../todos/editor-image.md): the functions of the shared units that differ, the borders, and the plan of the link.

## The census of another image

`homm4 --image editor census --write` reads the program alone, as for the game: `functions.tsv`, `relocs.tsv` and
`runtime-map.tsv` in `config/retail/editor/`. The editor has no relocation table either. Two things differ from the game and are
rules of the census now: a number of the data that looks like the address behind a call (the grey `0x606060`) starts no function
when the function goes on behind it, and `SRCAND` (`0x008800C6`), which the editor pushes for `BitBlt`, is a number although it
lies in the editor's data. `link-order.tsv` of the editor is kept by hand: [how its borders were found](../reference/campaign-editor.md).
