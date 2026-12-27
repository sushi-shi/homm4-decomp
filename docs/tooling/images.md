# Images: more than one program

The repository rebuilds the game, `heroes4.exe`, and the campaign editor, `campaign_editor.exe`, which was compiled from the same
sources and its own. Each program is an **image**. The game is the default image, `game`. Another image is a row of `[inputs]` in
`config/project.toml` with `image = "KEY"`:

```sh
homm4 --image editor build --fast terrain
homm4 --image editor placements --write
homm4 --image editor census --write
```

`--image KEY` stands in front of the command. It sets `HOMM4_IMAGE`, which every step of the build inherits (`homm4.core.image`).
Without it every command works on the game as before, and writes what it wrote before. The commands that know another image are
`configure`, `build`, `status`, `sema`, `cc`, `claims`, `model`, `delink`, `normalize`, `report`, `census`, `link-view`,
`placements` and `library-objects`; the others read tables that only the game has, and refuse. Of `sema` the views `diff`,
`disasm`, `read`, `find`, `xref` and `rva` work; a function that nothing of ours claims yet appears there with its name from
`config/symbols/<image>/` and the tier of that name. The other views need a debug build, which only the game has.

| Image | Program | Flags of its own objects |
| --- | --- | --- |
| `game` | `heroes4.exe` of Complete 3.0 | `/O2 /Ob2 /GX /GR /MT`, precompiled header |
| `editor` | `campaign_editor.exe` of Complete 3.0 | `/O2 /Ob2 /GX /GR /MT /Gr`, no precompiled header in the sources it shares with the game |

## Where an image keeps its state

| What | Game | Another image |
| --- | --- | --- |
| Tables of the program | `config/retail/` | `config/retail/<image>/` |
| Imported names | `config/symbols/` | `config/symbols/<image>/` |
| Units and flags | `config/units.toml` | `config/units.<image>.toml` |
| Ledger of the scores | `config/match_baseline.tsv` | `config/match_baseline.<image>.tsv` |
| State of the link | `config/link_state.tsv` | `config/link_state.<image>.tsv` |
| What the build makes | `build/{gen,objdiff,delink,pdb,link}` | `build/<image>/{gen,objdiff,delink,pdb,link}` |
| Graph of the build | `build.ninja`, `build/fast.ninja` | `build/<image>/build.ninja`, `build/<image>/fast.ninja` |
| Folder that the compiler sees | `C:\Work\game` | the `folder` of its row: `C:\Work\campaign_editor` |

The compilers, the Wine prefix and the programs under `build/orig/` are shared. `homm4.core.image.path()` turns a path of the
game into the one of the selected image, and returns it unchanged for the game. A table that somebody keeps by hand or imports
(`names.tsv`, `unit-names.tsv`, `folds.tsv`, `post-link-edits.tsv`, `source-times.tsv`, the tables of `config/symbols/`) may be
absent in another image and is then empty. The pages of the scores are the game's; `homm4 --image editor status update` writes
the editor's ledger alone.

## Sources

One fact stands in one place. A source that both programs compile is one file, in `src/game` or `include/game`, and is compiled
twice: `config/units.editor.toml` names it again, with the editor's flags. Its `VA` and `DATA_AT` lines are the game's and are
not read for the editor. The editor's own sources stand in `src/campaign_editor` and `include/campaign_editor`, the name of the
folder that its makers compiled in; there a plain `VA` line is the editor's address. The compiler sees the files of all four
folders in one, as the makers had them, so no two of them may have the same name.

## Where a shared source stands in the editor

No map of the editor is known, so nothing lists its names. `homm4 --image editor placements --write` derives
`config/retail/editor/placements.tsv` from the census and from our objects, compiled with the editor's flags. It does LINK's work
backwards:

| Evidence | What it means |
| --- | --- |
| `claim` | A function of the editor's own sources stands where its `VA` line or `names.tsv` says. It has no row; what it refers to has. |
| `body` | Outside of its relocated fields the function has the bytes of exactly one function of the editor. A function that only its unit can define is looked for in the unit's stretch of `link-order.tsv` alone, an inline function or a copy of a template in the whole program. |
| `table` | The initializers of a unit stand in the editor's table of initializers in the order of our object. |
| `name` | The editor's table of imported names has the name at an address where our function has the editor's bytes. It counts as one voice. |
| `referent` | A field of a placed piece refers to the name: the editor's bytes in that field give the address. Every field has one voice, and a place needs more voices than any other. Only a piece whose other bytes the editor has is asked. |

The claims of a shared source take their addresses from this table, and the model names from it what no claim names. Several of
our names at one address are a function that LINK folded: the first is the name, the others are folds. A name that would have two
addresses has none.

The table is derived, so the order is: build the units, write the table, build again. In a checkout that has not compiled every
unit, `--write` lays its rows over the table and removes none; the whole table is written where all objects are. At a conflict of
a merge take either side and write it again. Read the scores with this in mind: a
variable that a single field refers to has its address from that field, so the field cannot differ. A function is compared byte
for byte wherever it was placed.

A function of a shared source that only the editor has, or that it compiled from another text, gets a row in
`config/retail/editor/placements-by-hand.tsv` (`rva size kind name unit`), which goes before the derived table. `include/game/va.h` is read by every unit of the game, so it gets no macro for this.

## A unit of the editor's own

`listbox_with_delete_handler` is the example: one source, one header, three functions.

1. The object has a row in `config/retail/editor/link-order.tsv`; its name is the unit's name.
2. The source goes to `src/campaign_editor/<unit>.cpp`, its header to `include/campaign_editor/`. The first line is
   `#include "stdafx.h"`: MFC's headers, `<string>` and `va.h`. Headers of the game are included by their bare names,
   `#include "handler.h"`: the compiler sees all four folders as one.
3. A row in `config/units.editor.toml`, in the alphabet: `unit`, `source` and `flags = "editor_own_o2_ob2_mt_gx_gr"`. These are
   the flags of the shared units, `/Gr` among them, and `stdafx.h` precompiled (`stdafx` is the unit that makes it). MFC's headers
   are found by `toolchain_includes` of that file.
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

What is chosen and not proven says so in the files: the name `stdafx.h`, what it includes, and that own units read it precompiled.
The trial unit comes out the same with and without the precompiled header.

[What is open](../todos/editor-image.md): the functions of the shared units that differ, the borders, and the plan of the link.

## The census of another image

`homm4 --image editor census --write` reads the program alone, as for the game: `functions.tsv`, `relocs.tsv` and
`runtime-map.tsv` in `config/retail/editor/`. The editor has no relocation table either. Two things differ from the game and are
rules of the census now: a number of the data that looks like the address behind a call (the grey `0x606060`) starts no function
when the function goes on behind it, and `SRCAND` (`0x008800C6`), which the editor pushes for `BitBlt`, is a number although it
lies in the editor's data. `link-order.tsv` of the editor is kept by hand: [how its borders were found](../reference/campaign-editor.md).
