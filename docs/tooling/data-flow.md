# Data flow

Every step is one command and one ninja edge. It reads files that earlier steps wrote or that Git tracks,
and it is the only writer of its output.

```
 tracked by hand or by a census command          made in build/, never tracked
 --------------------------------------          -----------------------------

 heroes4.exe (not in Git)
 post-link-edits.tsv ------------- link-view --> gen/link_view.exe
                                                     |
 functions.tsv  relocs.tsv                           |
 link-order.tsv ------------------ delink <----------+
                                     |
                                     +---------> objdiff/raw/UNIT.obj      retail code, address names
                                     +---------> gen/funclets.tsv              |
                                                                               |
 src/  include/  vendor/                                                       |
 units.toml  source-times.tsv ---- cc ---------> objdiff/base/UNIT.obj         |
 exact/names-in-front.tsv -----------+                |                        |
                                     |                |                        |
                                   claims ------> gen/claims/UNIT.tsv          |
                                                      |                        |
 symbols/*.tsv  names.tsv  smartheap.tsv              |                        |
 folds.tsv  runtime-map.tsv ------ model <------------+                        |
                                     |                                         |
                                     +---------> gen/symbol_names.tsv          |
                                                      |                        |
                                   normalize <--------+--- base ---------------+
                                     |
                                     +---------> objdiff/normalized/{base,target}/UNIT.obj
                                     +---------> objdiff/findings/UNIT.tsv
                                     |
                                   report -----> objdiff/report/UNIT.json
                                                      |
 match_baseline.tsv  <------------ status update <----+
 docs/scores.md  <-----------------------+--- link_state.tsv <--- link-diff --write
                                         +--- docs/cleanup/levers.md
```

`homm4 names-in-front --write` compiles the units with a function below 100 again, each with 0 to 63 names more, and writes what `cc`
tells the compiler of them ([the page](../reference/names-in-front.md)):

```
 src/  include/  units.toml ------ names-in-front --> told/trial/UNIT/N/UNIT.obj     compared and thrown away
 objdiff/raw/  gen/symbol_names.tsv ---+
                                       +------------> exact/names-in-front.tsv
```

Beside it, and only when `homm4 sema shape` asks for it:

```
 src/  include/  vendor/
 units.toml ---------------------- cc --debug --> debug/UNIT.obj
                                                      |
 symbols/shapes.tsv  symbols/units.tsv ----------> sema shape ----> text
                                                      +----------> sema first ----> build/sema/first-users.tsv
                                                                      with --lost: text
```

The order of the functions is compared without a link, by `homm4 order`:

```
 objdiff/normalized/  gen/symbol_names.tsv
 objdiff/raw/  link-order.tsv -------------------> order ----> text
```

The data, by `homm4 data`: contents, section and order of .rdata, .data and .bss, and the records of `throw`. The addresses come
from the pairs of exact functions and from the pointers in the data itself. It names every pointer that it cannot check, and what the
executable has between our pieces, for example another row of a table:

```
 objdiff/base/  gen/symbol_names.tsv ------------+
 objdiff/raw/  link-order.tsv  link_view.exe ----+--> data ----> text
```

The link, `homm4 link`. It takes the objects of the last build, compiles nothing, and sorts what LINK does not find by its cause.
LINK runs on Microsoft's MSVCRT.DLL, because its qsort decides the order of the imports and which of several equal functions stays.
SmartHeap comes from our source in `vendor/smartheap-6.01`: LIB makes `haw32m.lib` of its 18 objects as the compiler wrote them. The
one object of Miles gets the signature of its maker's compiler (`vendor-objects.tsv`). No byte comes out of the original:

```
 objdiff/base/  link-order.tsv --------------------------+
 objdiff/base/, SmartHeap and Miles -----------+         |
 vendor-objects.tsv ---------------------------+         |
 vendor/*/mss32.c, binkw32.c --CL, LINK /DLL---+--> *.lib +--> LINK --> link/heroes4.exe  link/heroes4.map
                                                         |                  |
 src/game/gamespy_*.c, smart_heap*.c --> link/*.obj -----+                  |
                          gamespy.tsv -----^             |                  |
 src/game/heroes4.rc ----------> link/heroes4.res -------+                  +--> link/unresolved.tsv
 the libraries of Visual C++ and of DirectX 8.0 ---------+
```

`homm4 link --exact` links the same objects a second time and tells a copy of LINK what only chance decided in the original: [the
byte-identical executable](../reference/exact-link.md). Recovered structure goes into the source and shortens its tables; the kind
`mark` changes one byte in the copy of an object, the others only an order or a number in its tables. `--write` leaves out every
choice among equal functions that the stock LINK makes right by itself; `homm4.build.chosen` calculates that from LINK's list and
sort, without a link:

```
 link/heroes4.rsp and what it names --+
 objdiff/base/ -----------------------+--> copies --> LINK, a copy --> link/exact/heroes4.exe  link/exact/heroes4.map
 config/exact/*.tsv -----------------+
```

`homm4 link-diff` compares the two images: the sections, the imports, the objects by compiler, and one line for each unit whose
length is another one, with the cause:

```
 link/heroes4.exe  link/heroes4.map -------------+
 gen/link_view.exe  link-order.tsv --------------+
 gaps.tsv ------------------------------------+
 gen/symbol_names.tsv  functions.tsv ------------+--> link-diff ----> text
```

`homm4 link-diff --shifts N` walks through the whole of .text, the libraries and the cleanups of exceptions included. It lists the
first N places where the distance to the original changes, each with its cause, and then what every cause does to the section: how
much of it would stand at its address if that cause alone were gone. `--cause order` lists only the steps of one cause.

`homm4 link-diff --beside` takes the places out of the comparison: each function and variable lies beside the one of its name, and an
address in it is equal if both sides lead to the same name. It lists what differs then, and the variables of the original that have no
name yet. It reads the objects that LINK read, too, because the map has no static variables. An object that was compiled again since
the link is left out where it no longer fits the program, and more is unknown then: so ask right after the link.

```
 link/heroes4.exe  link/heroes4.map  objdiff/base/*.obj --> the names of ours ------------+
 gen/link_view.exe  gen/symbol_names.tsv  functions.tsv  relocs.tsv --> the original's ---+--> link-diff --beside ----> text
                                                                                          +--> link-diff --write -----> link_state.tsv
```

`homm4 link-diff --causes` gives every byte that `--beside` does not find equal exactly one cause, and lists what is a mistake of ours:
other contents, another length, a field that means something else. The rest is the choice among equal functions, the order of type
information, or a thing without a name. It also counts what stands out of order, and names the exact functions whose cleanups do
(`homm4.build.causes`). It reads the same files as `--beside` and `build/gen/funclets.tsv`.

`homm4 link-diff --laid` says how many bytes of the file are really wrong. It lays every section of our objects and of the libraries at
the address that its names have in the original, translates the addresses in it, puts LINK's filler between them, and compares the whole
file, header and resources included (`homm4.build.laid`; the data in `homm4.build.in_order`). What is not equal then does not come from
the order, and it has a cause: a function that is not exact, another of several equal functions, a mark in the type information, the
order of the imports. .bss has no bytes to compare, but a variable that is missing or too small leaves a gap there. It also says where
each byte of the file comes from. The one number stands last.

```
 link\/heroes4.exe  .map  .rsp  objdiff\/base\/*.obj  *.lib --> sections, sizes, alignments, header, resources ---+
 gen\/link_view.exe  gen\/symbol_names.tsv --> the addresses of their names, the bytes ---------------------------+--> --laid --> text
```

All these questions can be asked of an image that was kept: `--image FOLDER`, with the program, its map, response file and resources, the
libraries, the objects in `base`, those that we make for the libraries beside the program, and `symbol_names.tsv`. Objects that are newer
than the image are named first.

`homm4 link-diff --merged` lists the functions that LINK made one in the original and not in ours, or the other way round. It pairs
the two images by the slots of their virtual tables, which also name the adjustors. LINK merges only functions whose checksums are
equal ([the rule](../matching/README.md#what-the-choice-among-equal-functions-says)), so it says what the compiler put into each.
It reads the objects, too: ask right after the link.

```
 link/heroes4.exe  link/heroes4.map  gen/link_view.exe --> the slots of the tables ---+
 gen/symbol_names.tsv  objdiff/base/*.obj --> names and checksums --------------------+--> link-diff --merged ----> text
```

`homm4 projects --write` puts the same sources, flags and libraries into `src/heroes4.dsw` and `src/game/heroes4.dsp`
([the Visual C++ 6 project files](../reference/vc6-projects.md)).

`homm4 clean` writes [the source branch](clean-source.md), and `--verify` builds it with the tools that the branch itself has:

```
 src/  include/  vendor/  docs/ --+
 the tables of the link ----------+--> clean ------------> build/clean/ --publish--> the branch source-complete-3.0
 config/exact/*.tsv --------------+                             |
 core/exact_link.py --------------+                       CMake, Ninja
 scripts/homm4/clean/project/ ----+                             |
 objdiff/base/*.obj  link/exact/heroes4.exe --> clean --verify <+--> build/clean-exact/

 editor/objdiff/base/*.obj --link.prepare--> clean.editor --> cmake/campaign_editor/, src/campaign_editor/CMakeLists.txt
 editor/link/exact/campaign_editor.exe --> homm4 --image editor clean --verify --> build/clean-exact.editor/
```

What the cleanup reads, `homm4 debt`: one line for each kind of thing that a reconstruction leaves in the source and its authors
would not have written. `homm4 build --fast` asks it for the few kinds that move the inliner and prints a line for a unit that has a
place without a review, and for a flagged lever without a row.

```
 src/  include/ ---- scan, with libclang --> shared/debt/UNIT.HASH.json
                                                      |
 symbols/variables.tsv  symbols/shapes.tsv            |
 reviews/debt.tsv  cleanup/levers.md ------------> debt ----> text
 debug/UNIT.obj ---- sema first ----------------------/
```

`build/shared/` is that of the checkout with the main branch, for all worktrees. The hash is that of everything the record comes from:
the texts of the unit and of the headers it reaches, the scan and clang. A worktree reads only the units whose texts nobody has read yet;
a record that nobody has asked for in a week goes away. `homm4 inlines` keeps the trees of its functions there in the same way.

`homm4 name-review` reads the declarations of the same scan, `config/symbols` and the type information in both programs, and writes the
names that no witness has into `config/reviews/name-review.tsv`: [names that are ours](../cleanup/name-review.md). `homm4 enums` does the
same for [each enumeration](../cleanup/enums-constants.md#one-row-for-each-enumeration). Both read the table that they write, for the
verdicts that somebody put there by hand:

```
 shared/debt/UNIT.HASH.json --------------------+
 symbols/*.tsv  orig/heroes4.exe ---------------+--> name-review --write --> reviews/name-review.tsv
 orig/editor-3.0/campaign_editor.exe -----------+--> enums --write --------> reviews/enums.tsv
 the verdicts in the same two tables -----------+
```

`homm4 enums --by-value` and its other options [by value](../cleanup/enums-constants.md#names-and-numbers-by-value) ask clang where each
name and each number goes, and join the answers of all units:

```
 src/  include/ --- enum_sites, with libclang --> shared/values/UNIT.HASH.json
                                                             |
                                                             +--> enum_values --> gen/enums/names.tsv  places.tsv  numbers.tsv
 reviews/value-places.tsv, for its verdicts -----------------+--> enums --write --> reviews/value-places.tsv
```

Lists of places, such as the output of `homm4 debt --sites`, are made when somebody needs them and are not kept.

`homm4 name-guess` reads the `DATA_AT` lines of the source, `retail/bss-order.tsv` and `symbols/variables.tsv`, and prints names that fit the
place of a variable. It writes nothing: [looking for a name](../matching/README.md#looking-for-a-name).

The sizes of the classes, `homm4 sizes`. The executable gives them in its type information, in front of each `new` and in the functions of
arrays, vectors and lists; the names come from the type information or from our object, which calls the class by its own name where LINK
has folded two functions. Our side is the layout that clang gives the class in the scan of `homm4 debt`:

```
 gen/link_view.exe  gen/symbol_names.tsv --+
 objdiff/base/ ---------------------------+--> sizes --> retail/class-sizes.tsv  text
 shared/debt/UNIT.HASH.json --------------/
```

That no class differs says less than it seems. Most proofs come from functions whose code already equals ours, and there the sizes have
to agree. Only two things can contradict our source: the type information, and a wrong name, because the names in our tables of functions
of `vector<T>` have to fit the number by which the code divides. Three kinds of proof, `base`, `place` and `derived`, show only how large
a class can be; they count where our size is just that.

`homm4 sizes --mark include/game` writes the table into the headers, `}; // SIZE(t_army, 0x180)`, and `homm4 sizes` names the files whose
marks are not those of the table. The mark is a comment and no macro: the definition of a macro in one header already changes the order
of what Visual C++ writes into an object.

The map of our debug build beside that of October 2002, `homm4 debug-map`. What Complete changed since then has its reason in
`reviews/debug_map.tsv`, and a function that we lack its verdict in `reviews/absent.tsv`; the model asks the same tables before it
reports a name that differs from homm4-symbols. `homm4 debug-map --numbers UNIT` compares only the numbers of the initializers and says
which headers stand in front of the first one that differs. `--cause callee` finds the wrong types that Complete cannot show, because
the code is the same: a function with the length and the calls of 2002 cannot call something that 2002 has nowhere.
`--cause constant` compares the real numbers, whose spelling the release hides, and `homm4 sema open` lists what 2002 has in another
form, with what was tried; `--write-readme` makes [a page](../todos/debug-forms.md) of it. The comparison of each unit is kept in
`build/shared/forms`, so only the first run takes minutes. `homm4 sema forms FUNCTION --behind FILE --as NAME` is for a
constructor or a destructor of a class that Complete changed: the text of FILE, a class of its own with the bases and members of
2002, is compiled behind the unit's source, and its function NAME is compared with what 2002 has for FUNCTION.

`homm4 sema dropped` holds the functions that LINK dropped against the same shapes, the campaign editor and the older programs. No score
knows of them; `--write-readme` makes [their page](../todos/dropped-functions.md).

```
 debug/UNIT.obj, of here or of the main checkout --> link/debug.map --\
 symbols/shapes.tsv  symbols/places.tsv -------------------------------+--> debug-map ----> text
 reviews/debug_map.tsv  reviews/absent.tsv ---------------------------/
```

```
 debug/UNIT.obj  symbols/shapes.tsv --> shared/forms/UNIT.HASH.json --\
 inlines/read/FILE.tsv  inlines/lost.tsv  reviews/absent.tsv ----------+--> sema open --> text, docs/todos/debug-forms.md
 retail/older-versions.tsv --------------------------------------------/
      ^
      +-- debug-map --versions <-- our sources, with /Gr for the first two <--> orig/ru-1.0  orig/chs-1.1  orig/us-2.2
```

Another program made from the same sources, `homm4 --image editor` ([images](images.md)), goes through the same steps with its own
tables and its own folder in `build/`. One table is new there, because no map names the program's functions:

```
 retail/editor/functions.tsv  relocs.tsv  link-order.tsv
 units.editor.toml --- cc --> editor/objdiff/base/UNIT.obj --- placements --write --> retail/editor/placements.tsv
 retail/editor/placements-by-hand.tsv ------------------------------------------------------+--> claims, model: as above
```

Our source with the compiler of the Traditional Chinese edition beside that program, `homm4 second-target`
([how to read it](../matching/second-target.md)). The compiler and the program are pinned in `project.toml`, `[second_toolchain]` and
`[inputs.cht-3_0]`; nothing else reads them:

```
 gen/link_view.exe  orig/cht-3.0/heroes4.exe ---- once --> second-target/functions.tsv  fields.tsv --\
 src/  include/  second-target/toolchain/ ---------------> second-target/objects/UNIT.obj -------------+--> second-target ----> text
 gen/symbol_names.tsv  objdiff/raw/  objdiff/report/ -------------------------------------------------/     sema diff --second-target
```

Functions that LINK dropped from the game beside the campaign editor, which has them, `homm4 second-target --editor`
([why](../matching/second-target.md#the-campaign-editor-of-complete)). `[inputs.editor-3_0]` pins the program and names its flags:

```
 src/  include/ ----------------------------------> second-target/editor/UNIT.obj --\
 orig/editor-3.0/campaign_editor.exe  retail/editor-pairs.tsv ------------------------+--> second-target --editor ----> text
                                      retail/editor-units.tsv --------------------------> second-target --editor --order
```

The calls that the Mac program still makes and our source does not, `homm4 mac` ([what they are worth](../matching/mac-program.md)). Both
programs are optional inputs in `project.toml`, and nothing else reads them. `homm4 mac pairs --write` is the only writer of the pairs:
`homm4 mac folded` lists the calls where ours names another function than the Mac's, of functions that Complete has in one copy. On 26
December 2026, with 8,443 pairs, it had 24 rows, all of them instances of one size (`get` and `put` of `bool` and `char`, of `int` and
`long`, three vectors), which are equal in the Mac program as well; where 2002 has one of the two names in the unit, it has ours.

```
 orig/mac-2.2/Heroes 4.pef ---------------------+
 debug/UNIT.obj --> mac/ours.pickle ------------+--> mac pairs --> retail/mac-pairs.tsv --\
                                                                                           |
 gen/link_view.exe  orig/us-2.2/heroes4.exe -- once --> mac/us-2.2.tsv --------------------+--> mac leads --> mac/leads.tsv  groups.tsv
 symbols/shapes.tsv --> mac/2002.pickle ---------------------------------------------------+--> mac calls --> text
 reviews/mac.tsv --------------------------------------------------------------------------/
```

The inline functions and macros, and where one of them is written out by hand, `homm4 sema inlines` (its `--help` says how to read
a line). The debug build is the strong witness and stands first: a function with its size and calls is settled, and where it has a
call more, the functions that fit its distance are named. Code that only looks like a helper is proposed for functions that the
debug build does not have. `homm4 inlines --progress` counts both kinds and what is left to read. A function whose parameters
changed after the debug build is compared with the one function of the debug build that has its name and class (`other parameters
there`).

`inlines/game.tsv` is written by `homm4 inlines --write` from our source and the debug map, its column `cost` by `homm4 vc6
costs`; the other tables hold what the libraries give and were collected, in the same columns. That a function is of 2002 is read
from our debug objects, so `--write` refuses while a unit has none made from the source as it is. Its notes are entered by hand and
follow the function when its signature or place changes; a note whose function is gone is printed. `inlines/lost.tsv` says what became
of the inline functions that the debug build has first in a unit and ours lacked, `inlines/read/FILE.tsv` which functions somebody
has read. `sema inlines UNIT --read` leaves a function alone that somebody has read and that is still the same; the function
itself as the target, or `--again`, enters it anew and keeps the former note behind the new one (`; before: `); only `--replace` drops
it, for a note that is settled or was wrong. `homm4 inlines --repeats` looks for text that stands three times and has no helper.

```
 src/  include/ ---------- trees, with libclang --> trees/UNIT.json --\
 inlines/*.tsv ---------------------------------------------------------+--> inlines.bin (rows, their users) --\
                                                                                                                |
 debug/UNIT.obj  symbols/shapes.tsv --> sema shape --> places of a function that 2002 has otherwise ------------+--> sema inlines --> text
              \                                                                                                 |
               \--- inlines --progress --> inlines-calls.bin (how far behind the call in front each is called) -+
                                      \--> inlines-state.tsv (every function: equal, differs, not in 2002)
```

The order inside a unit that follows from the compiler's memory, `homm4 order --states`. Nothing reads its table, and no source is changed:

```
 link/heroes4.exe  .map  gen/link_view.exe ------> order/places.tsv  order/checksums.tsv --+
 vc6/adjustor-blocks.tsv ------------------------------------------------------------------+--> order/states.tsv
 tools/vc6/memory.c --> vc6/COMPILER/memory/ --+                                           |
 src/  include/  units.toml -------------------+--> vc6/memory/UNIT/ --> tools/vc6/heap.c -+
```

And what `homm4 vc6` makes to look into the compiler ([its documents](../vc6/README.md)):

```
 vc6/builds.toml  vc6/names.tsv
 the DLLs of the toolchains -------- vc6 places --> vc6/COMPILER/places.tsv
                                                      |
 tools/vc6/shim.c  hook.h ------------------------> vc6/COMPILER/bin/      a copy of the compiler with the shim
                                                      |
 src/  include/  units.toml ----------------------> vc6/units/UNIT/        its intermediate files and a trace
                                                      |
 vc6/tuples.tsv ----------------------------------> vc6 il, cb, ... -----> text
```

`homm4 COMMAND --help` describes each step; the command has the name in the picture.

`homm4 build` runs the four steps between the compiler and the score. By hand one of them is of use when it stops or when its
table does not say what one expects:

| Command | Its answer | Read it when |
| --- | --- | --- |
| `homm4 claims UNIT` | which compiled function is which definition, and which address it claims | a claim is lost, or a static initializer got the wrong address |
| `homm4 model` | the one name of each address, and `FINDING` where the source and homm4-symbols differ | an address is claimed twice, or a renamed function still has its old row in `names.tsv` or `folds.tsv` |
| `homm4 normalize UNIT` | both objects with the same names, and in `objdiff/findings/UNIT.tsv` what has none | a function has the right code and still not 100 |
| `homm4 report UNIT` | the score of each function, by objdiff | never by hand: `homm4 build --fast UNIT` prints it |

## What follows from it

- **The retail half never depends on our source.** `raw/` is made from the executable and the retail
  tables. Its symbols are addresses (`fn_401450`), so a name that changes does not remake it.
- **Names meet in one place.** `model` joins claims, imported names and names given by hand. Two claims on one
  address, a claim that is not the start of a function and a wrong size stop it. `normalize` reads only its
  result.
- **A line is a line of the file.** The compiler counts anew behind a `#line` (it stands above each use of `__LINE__` whose number the
  original has kept); `core.line_numbers` turns its numbers back before anything else reads them.
- **`normalize` gives both objects of a unit the same names** and writes down what it could not settle:

  | Finding | Meaning |
  |---|---|
  | `unnamed` | our code refers to a symbol without an address; the text proposes the address that retail uses there |
  | `constant` | a string or number whose bytes differ from those in the executable |
  | `handler` | an exception handler whose tables or funclets differ |
  | `missing` | a function of this unit that our object lacks |
  | `extra` | a function of our object that stands in another unit or has no address |

  A reference that is not settled keeps two different names and costs score.
- **`cc` of the unit with `/Yc` has a second output**, `objdiff/base/precompiled.pch`. Every unit with `/Yu` reads it, so ninja
  makes it first, in both graphs.
- **Nothing reads the ledger** except `status`.
- **`sema shape` ends in text.** It compares our source with the debug build of October 2002, and nothing reads its result or the
  objects in `debug/`. `homm4 build` does not make them. `--helpers` turns it into the search for lost helpers: which inline
  functions a unit used first in the debug build (`lost`), which only ours calls that early (`extra`), and which of its functions
  have fewer calls than there (`calls`). One of those has the helper written out. `called` is a helper that our unit calls but
  keeps in a source file, `absent` an ordinary function that ours lacks. `name` is one of ours that stands in the debug build
  under another name: class, signature and calls agree.
- **`vc6` ends in text too.** The objects of the copied compiler are compared with those of the untouched one and
  deleted; none of them reaches `objdiff/`. `vc6 predict-inline` also reads our object and `raw/`, as `sema` does.
- **`order` ends in text.** A function of ours that stands elsewhere than in the executable was defined in another place, or
  an inline function has another first user. Without a unit it prints one line for each unit that differs and the sums
  by cause; with units it shows each function and its neighbours in both. `order --states` ends in a table that nothing reads
  ([what it is worth](../matching/README.md#a-state-of-the-compiler)).
- An output is written only when its bytes change, and ninja then stops there (`restat`).

## Two graphs

`homm4 build` uses `build.ninja` with every unit. `homm4 build --fast UNIT` uses `build/fast.ninja`, where only
the named units have rules; the claims of the others are files as the last build left them. An edited header
therefore compiles the named units only.

A new checkout has no such files. There `--fast` cuts the executable first, reads in the original's object which addresses the
unit refers to, and also compiles the units that claim one of them. The names of all others come from `symbols/` until they are
compiled. `homm4 order`, `data`, `link` and `parity` need the objects of all units, so a whole `homm4 build` once.

## Outside the graph

These commands make tracked tables. They are run by hand, with `--write`, when their input changes:

```
 link_view.exe -- census ------------------> functions.tsv  relocs.tsv  runtime-map.tsv
 homm4-symbols -- import-symbols ----------> symbols/*.tsv
 functions.tsv, symbols/*.tsv, relocs -----> link-order --> link-order.tsv
 unit-names.tsv ---------------------------/
 the program, NAFXCW.LIB -- library-objects --> editor/library-objects.tsv     (the campaign editor only)
```

`homm4 delink` checks the census: every byte of `.text` must lie in exactly one function, piece of padding,
exception funclet, handler stub or switch table. It prints the sums and fails when a byte is left over.

`homm4 --image editor library-objects` says which objects of Visual C++'s libraries stand behind the campaign editor's own code, which
is linked with the static MFC ([editor-libraries.md](../reference/editor-libraries.md)). The game has only the runtime there, which
the census names.

## Between the branches

`homm4 ripple` carries a change from this branch outward ([ripple.md](ripple.md)). [config/branches.toml](../../config/branches.toml)
names the branches, how each takes the work of the one before it, and the checks of each step:

```
 decomp-complete-3.0 --export--> source-complete-3.0 --merge--> engine-complete-3.0 --merge--> new-world
        |                              |                               |
   homm4 clean --publish        a fresh clone:                  build/ripple/merge-engine:
                                nix run .#exact = the originals nix run .
                                nix run .       links           nix run .#cxx17, once it is there
```

`status` says for each edge whether the branch behind it has everything; `export` and `merge engine` do one step each in `build/ripple/`
and push only as a fast-forward, after the checks and after a search of the commits that the remote lacks.

## Order of the packages

`scripts/homm4/layers.py` holds one list. A package imports itself and those before it; `homm4 configure`
refuses anything else. The same module tells ninja which Python files a step depends on.
