# config

Facts, each stored once. `build/` is made from them and from the source.

| File | Holds | Written by |
|---|---|---|
| `project.toml` | the executable and the compiler media: sizes, hashes, paths | hand |
| `units.toml` | the units that have source: file, compiler, flags; the flags of the debug build | hand |
| `link_state.tsv` | how much of the linked program is the original, section by section | `homm4 link-diff --write` |
| `exact/fold.tsv` | which of several equal functions the original kept, where the stock LINK keeps another one, for `homm4 link --exact` and, copied by `homm4 clean`, for the exact build of the source branch: `rva unit name` | `homm4 link --exact --write` |
| `exact/checksum.tsv` | the adjustors of which LINK merges more or less than in the original, for the same: `rva unit name` | the same |
| `exact/order.tsv` | functions, tables and type information that stand elsewhere in their object than in the original, for the same, a row for each block of them that stands together: `rva unit section name last behind was` | the same |
| `exact/bss.tsv` | uninitialized variables that stand elsewhere in their object than in the original, for the same: `rva unit section name place was`. `.bss`: offsets, and for `-` the length of the unit's own variables; `common`: numbers among the common variables of the object. Only the editor has it | the same |
| `exact/mark.tsv` | the descriptors `??_R3` whose attributes in our object are not the original's, for the same: `rva unit name ours original`. This kind changes a byte in the copy of an object, no order | `homm4 link --exact --write` |
| `exact/names-in-front.tsv`, `exact/editor/names-in-front.tsv` | how many names more the compiler is told to count in front of a unit, for the functions that depend on it: `unit names fits turns`; [the page](../docs/reference/names-in-front.md) | `homm4 names-in-front --write` |
| `exact/clean-lines.tsv` | the files of the source branch that need the empty lines of its exact build, and a unit that shows it: `file unit`. `exact/editor/clean-lines.tsv` is that of the campaign editor. Missing until it is measured; then every file gets them | `homm4 clean --without-lines --verify` |
| `exact/link_state.tsv` | `link_state.tsv` of the exact link | `homm4 link-diff --write --image build/link/exact` |
| `match_baseline.tsv` | the banked scores, one row for each address | `homm4 status update` |
| `match_baseline.editor.tsv` | the campaign editor's scores | `homm4 --image editor status update` |
| `units.editor.toml` | sources and flags of the campaign editor, including the sources shared with the game | hand |
| `retail/editor/placements.tsv` | addresses in the editor inferred from its objects and census | `homm4 --image editor placements --write` |
| `symbols/functions.tsv` | names from the debug map: `rva tier kind unit name` | `homm4 import-symbols` |
| `symbols/data.tsv` | vftables, RTTI records and other data from the debug map | `homm4 import-symbols` |
| `symbols/units.tsv` | the debug map's objects in link order | `homm4 import-symbols` |
| `symbols/shapes.tsv` | sizes of the debug build's functions and the offsets of their calls: `unit kind size name calls` | `homm4 import-symbols` |
| `symbols/variables.tsv` | the debug build's variables, and the conditions of the asserts in its headers: `unit kind size name` | `homm4 import-symbols` |
| `symbols/places.tsv` | the place of each variable of the debug build: `unit section at size name` | `homm4 import-symbols` |
| `inlines/game.tsv` | the inline functions, helpers and short functions of the source and of the debug map, with their bodies | `homm4 inlines --write` |
| `inlines/ORIGIN.tsv` | the inline functions and macros of a library, in the same columns | hand or a script |
| `inlines/constants/ORIGIN.tsv` | the named numbers of a library: `name value home` | a script |
| `inlines/lost.tsv` | what became of the inline functions that the debug build has first in a unit and ours lacked, and three that only `.bss` shows: `unit function state note` | hand |
| `inlines/read/FILE.tsv` | functions that somebody has read beside them: `name hash note` | `homm4 sema inlines --read` |
| `reviews/bss-names.tsv` | variables whose name of ours does not fit their place in `.bss`, with the names that do, and what was tried: `unit key name scope window state names remark`; none is proven | hand |
| `reviews/absent.tsv` | ordinary and static functions of the debug build that our source lacks: `unit name verdict ours reason` | hand |
| `reviews/link-candidates.tsv` | functions that LINK may have seen and our objects lack or have as another kind: `question unit function size relocations place likely evidence`; [leads](../docs/todos/leads.md) | hand |
| `reviews/debt.tsv` | places that `homm4 debt` finds and that stay, with the reason: `kind file text reason` | hand |
| `reviews/files.tsv` | game files that were read whole and judged, with the hash of the text that was read: `file functions changed left sha256` | hand, the hash by `homm4 debt --read FILE` |
| `reviews/name-review.tsv`, `reviews/editor/name-review.tsv` | names of the source that no witness of the original has: `kind name file hint verdict why` | `homm4 name-review --write`, the last two columns by hand |
| `reviews/enums.tsv`, `reviews/editor/enums.tsv` | every enumeration: `file enum values proof leads verdict why` | `homm4 enums --write`, the last two columns by hand |
| `reviews/value-places.tsv`, `reviews/editor/value-places.tsv` | every place of the source that gets a bare number, or one value by names of two domains, with the verdict on its numbers: `place value names bare verdict why` | `homm4 enums --write`, the last two columns by hand |
| `reviews/debug_map.tsv` | what Complete does otherwise than the debug build, with the reason: `cause unit name reason` | hand |
| `retail/post-link-edits.tsv` | bytes that changed after linking: GOG's patches in the code and the header, SafeDisc's decoys | hand |
| `retail/marks.tsv` | the descriptors of the classes that have a base twice, with the unit whose copy the original has: `rva unit name` | `homm4 link --exact --write` |
| `retail/functions.tsv` | start and size of every function | `homm4 census --write` |
| `retail/relocs.tsv` | every absolute address in `.text` | `homm4 census --write` |
| `retail/class-sizes.tsv` | the sizes of classes that the executable proves, each with its strongest proof: `class source size proof named_by address places` | `homm4 sizes --write` |
| `retail/runtime-map.tsv` | functions of the C and C++ runtime, found by their bytes | `homm4 census --write` |
| `retail/link-order.tsv` | which unit owns which addresses | `homm4 link-order --write` |
| `retail/unit-names.tsv` | units that no symbol names | hand |
| `retail/names.tsv` | names that no source line can claim | hand |
| `retail/smartheap.tsv` | the functions of SmartHeap's 18 objects with the vendor's names: those of the program, and those that LINK dropped with a length and what they name | hand, from other versions of the library |
| `retail/gamespy.tsv` | the functions of three files of GameSpy's library, all dropped by LINK: `object position name state length relocs refers_to` | hand, measured on the published kit |
| `retail/folds.tsv` | further names of functions that the linker folded, with the reason | hand |
| `retail/vendor-objects.tsv` | the ranges of SmartHeap's 18 objects, with the unit of our source for each, and of one object of Miles | hand |
| `retail/bss-order.tsv` | the variables of each unit in the order that they have in `.bss` of the programs without a precompiled header, each by its address in Complete: `unit program namespace variables`; read by `homm4 name-guess` | a script, from the pairs of the functions |
| `retail/gaps.tsv` | data of the executable for which our source has no variable: `section start end before after read conclusion` | hand |
| `retail/second-pairs.tsv` | functions of the Chinese edition whose pair the two programs do not tell by themselves: `rva there what` | hand |
| `retail/editor-pairs.tsv` | functions that LINK dropped from the game and that its campaign editor has: `unit there name`; `homm4 second-target --editor --find` proposes rows | hand |
| `retail/editor-units.tsv` | where that editor has the 102 units of the game that it compiled itself: `unit start end`; read by `homm4 second-target --editor --order` | hand |
| `retail/older-versions.tsv` | functions of ours whose code the programs 1.0, 1.1 and 2.2 have, exactly or but for offsets: `function 1.0 1.1 2.2`, the function by its RVA in Complete or, without one, by its name | `homm4 debug-map --versions` |
| `retail/source-times.tsv` | compile times of the units with an unnamed namespace | hand, from RTTI names |
| `vc6/builds.toml` | the compiler's DLLs that `homm4 vc6` knows, by hash | hand |
| `vc6/names.tsv` | names of places in these DLLs, with the address in one build | hand |
| `vc6/tuples.tsv` | names of the operations in the compiler's intermediate files | hand |
| `vc6/known-differences.tsv` | where `homm4 vc6 check` finds our rules about the compiler wrong; it fails only for others | `homm4 vc6 check --write` |
| `vc6/adjustor-blocks.tsv` | which of two blocks of adjustors came first in the original, where no name tells it | hand |

Tables use RVAs. `VA()` and `DATA_AT()` in the source use virtual addresses, which are `0x400000` higher.

## A new import of names

```sh
homm4 import-symbols ../homm4-symbols --commit origin/master
homm4 link-order --write
homm4 build
```

The import reads the commit with `git show` and writes its hash into the tables. `git diff config` shows
what changed. The build then prints a `FINDING` for each claim in the source that differs from a tier A or B
name.
