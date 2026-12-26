# The last step of the link

When every function, table and variable of our program is the original's, some of them still stand in another order inside of
their units. This is the plan for that rest: what decides the order, what has to be settled first, and what is then done unit by
unit. The law behind it is explained in [What the order of code and data
says](../matching/README.md#what-the-order-of-code-and-data-says) and [A state of the
compiler](../matching/README.md#a-state-of-the-compiler).

**The order is not all that is left.** With all functions, tables and variables in the original's order inside of their
objects, LINK's own choice among equal functions is still right for only 475 of 919 (26 December 2026, `homm4 link --forced
checksum,text,data`); pure chance gives 474. The list that LINK sorts for it is not the original's, and [functions that LINK
dropped](dropped-functions.md) stand in that list, too. One wrong entry changes more than half of the choices, among shorter
and longer functions alike, and with ten wrong entries no trace of the right order is left at any length. So nothing gets
visibly better on the way: the choices come right with the last correction, not before.

**It is not a single mistake.** The right list would show all choices, a wrong one shows about 270 of the 758 that can be counted.
All lists that differ from ours in one entry were calculated on 26 December 2026: 31,566 without one function (best 336), 352,169
with another length or number of relocations for one (best 341), and 2,737,176 with one more function at the end of an object, of any
length and number that occurs (best 331). So it takes more than one correction, and all pairs are too many to try: the search is
closed. Four files of GameSpy's library are not known either, so the list cannot be completed from what is published, and [the
forced link](../reference/forced-link.md) keeps telling LINK this choice.

**The order of the inline functions does not bring the exe nearer.** The debug map of 2002 has 336 inline functions of 66 units in
another place than our objects (26 December 2026, 16:38). They are put right because 2002 proves them, not for the exe. For the
objects of main 8ad804945 the forced link has to put 824 sections elsewhere ([by unit](order-of-sections.md)):

| Sections | What decides their place |
| --: | :-- |
| 810 | the addresses of the classes in the compiler's memory: 463 of type information, 345 adjustors, and two functions of `abstract_town` that move with them |
| 13 | probably equal copies: `homm4 order` finds nothing wrong in front of them |
| 1 | the order in which the bodies are read: `bitset<188>::set` in `adv_blacksmith` |

An inline function in the wrong place acts on the 810 only as everything in front of a class does: it moves the address. So the
number does not fall with the functions that are put right, it jumps:

- 460 of the 824 sections are in 100 units that have none of the 336 functions, 364 in 30 units that have some. 99 of the 336 are
  in units in which no section has to move.
- From 8ad804945 to bd5e080c2, with changes in several sources and headers, `abstract_town` went from 69 sections to 40, `quest_site`
  from 7 to 47, and all units together from 824 to 949. Which change did what was not looked for.

So one unit that gets better says nothing, and the 810 wait for the freeze.

In short:

1. The place of type information, adjustors and marks follows from how much memory the compiler had used when it met each class.
   So it depends on every name that stands in front, in the source and in all headers that it reads.
2. Of 640 units 369 have such an order that the original shows. 240 of them are right as they are. For 121 of the other 129 a
   small change is known that gives everything at once, compiled and compared. 8 are open; for five of these a
   larger change was found later.
3. All these changes are choices and no findings, and any change of a header breaks them again. So they are made last, in one
   go, after everything else has stopped moving.

The numbers are those of 26 December 2026, 11:00, calculated with a copy of the source in which `DATA` was `DATA_AT` already
(below). `homm4 order --states` gives them for the present source; its table is `build/order/states.tsv`.

## What differs, and which law decides it

| What | Where | Law |
|:--|:--|:--|
| type information (`??_R0` to `??_R4`) | .rdata, .data | the class with the highest key first (the key: bits 2 to 13 of the address of the class) |
| adjustors | .text | the class with the lowest key first |
| marks: one byte in `??_R3` of a class | .rdata | of the classes that have `t_uncopyable` twice among their bases, the one with the lowest key is called ambiguous |
| an adjustor too many, 16 bytes in `adventure_ai` | .text | LINK merges equal adjustors only when their checksums agree, and the checksum depends on their order in the object. In `adventure_ai` it is `get_creature_array` of `t_creature_array`, which the original has in one with `get_adventure_object` of `t_adventure_object` (0x419d50); it turned with the headers of 26 December and was right before |
| 32 bytes of filler too many | .text | LINK's choice among equal functions. With it they are gone, with the right order alone they stay |
| 32 bytes too few in memory | .data | type information in another order needs less filler. In main bd5e080c2 four units, 8 bytes each: `adv_abandoned_mine`, `adv_artifact_pile`, `combat_actor_model_cache`, `scrollbar` |

**Nothing else is left**, but for the code of SmartHeap and Miles, which comes out of the original in every link. Forced links of main
bd5e080c2, with one kind of decision left out after the other:

| As in the original | .text | .data | Bytes wrong at the same offset |
| :-- | --: | --: | :-- |
| nothing: the stock link | 48 too many | 32 too few | 5,456,240 in .text |
| the order | 32 too many | right | 5,354,232 in .text |
| the choice among equal functions | 16 too many | 32 too few | 4,853,214 in .text |
| both, but not the adjustor of `adventure_ai` | 16 too many | right | 4,842,682 in .text |
| all | right | right | 6 in the whole file, all of them marks |

By `homm4 link-diff --laid`, which puts each thing at its place and so leaves the order out, 27 bytes in 23 places are wrong
(main of 26 December 2026, 09:15): 18 marks in 12 units, two bytes in a table of `castle_gate` and three in one of `adventure_ai`, and four in
the lengths of the header. The marks and the adjustors turn with every header, so their number goes up and down until the freeze.

## What has to be settled first

Each of these moves many units, so it comes before the freeze.

1. **What the original declares earlier.** A pair of classes that stand close together in memory tells which one the original
   named first, and the other editions of the game tell whether a pair is close. Four places are settled that way. In three the
   header is not known yet:
   - `t_dialog_box_cache` or its base, in `basic_dialog`;
   - `t_pointer_cache<T>` or `t_abstract_cache<T>`, in `adv_object_strings`, `campaign_file_header`, `combat_obstacle_placer`
     and perhaps `heroes4`;
   - `t_abstract_bitmap<t_pixel_24>` or `t_memory_bitmap<t_pixel_24>`, in `bitmap_raw`.

   Two weak leads: `t_creature_stack` in front of `t_creature`; more between `t_has_defense` and `t_abstract_creature`.
2. **`va.h` stands in `precompiled.h`.** Our macros for addresses are no part of the original. In front of the classes of each unit
   they moved nearly all units. In the precompiled header they move fewer, but not none: without them 91 of 656 objects have thunks and
   type information in another order. [The reason was one name, `DATA`](../matching/README.md#the-precompiled-header). So the macro is
   called `DATA_AT` now, and the order in our objects has no trace of our claims, as in the original.

   Which order is nearer to the original the thunks do not say. Of 1,900 pairs, with chance at about 950, these stand right:

   | Source | `va.h` in each unit | in `precompiled.h` | without |
   |:--|--:|--:|--:|
   | the one in which `va.h` was moved | 1,108 | 993 | |
   | the same with later changes of headers | | 937 | 939 |
   | 26 December | | 974 | |

   Only the numbers of one row can be compared: changes of headers move them as much as `va.h` does.
3. **All names, headers and includes** that somebody still wants to change.

## The freeze

Frozen are all headers of the game, and each source from its first line to the last class that it makes, which in practice is
the whole file:

- names of every kind, also of parameters, local variables and include guards;
- declarations, their order, and bodies: one statement more in an inline function counts;
- `#include` lines and their order, macros, typedefs, enums;
- the names of the files, the options and the folders of the compiler.

Free at any time are comments, empty lines, indentation, `VA(...)` and `DATA_AT(...)`, documents and tools, and `config/` but for
the options of the units. A name that turns out wrong later can still be changed. Then every unit that reads it has to be
calculated and compiled again: one unit for a name in one source, nearly all for a name in `counted_ptr.h`.

## The steps

1. Everything above goes in, and then nothing that is frozen changes any more.
2. Done on 26 December 2026: the macro `DATA` of `va.h` is `DATA_AT`, in the sources, the scripts that read the claims, and the
   pages. The exact build of the source branch needs no macros any more, which its next whole proof has to show. The line
   `#include "va.h"` stays, there and here, or two functions get other code
   ([which](../matching/README.md#the-precompiled-header)).
3. `homm4 link`, then `homm4 order --states`. The first run takes about twenty minutes on six cores. The table says which units
   are right and gives a state for the others.
4. For each unit of the table that is not right, one change in its own source, so no unit disturbs another. `homm4 order
   --states UNIT` lists every state that it found, and says for the new text whether it is right. Each change that is only a
   lever gets a comment and a line in [the list of levers](../cleanup/levers.md).
5. `homm4 link` and `homm4 link-diff --laid`. `adv_artifact_pile` and `adventure_ai` have to go in together: each of them alone
   moves the end of .data by 8 bytes.

**What to choose, best first.** Nothing proves any of these changes, so take what a person would have written:

1. another order of two declarations, or a forward declaration that a class in the unit's own header needs;
2. an `#include` that the source does not need, at its place in the alphabet (544 of 572 sources list them so); not one that
   brings an initializer, whose number in 2002 is known;
3. another natural name for something whose name is ours;
4. a class named once more in front of the headers, or a plain name that nobody uses. The states of the table are of this kind:
   they prove that a small change is enough.

A name with a witness is never touched, and no helper, type or call goes for an order.

**Tried on a copy, 26 December 2026.** Steps 2 to 4 were begun for one state of the source and then left, because a forced link can
give the order for now. For 47 of the 127 wrong units one of the first 40 `#include`s that were tried gives everything, so choice
2 of the list above carries far. For five of the open units there is a change, too (below). None of it holds for a later source: only
the way does.

**Where the unit's own header makes all classes that decide**, only a line in front of that `#include` helps: so in `adventure_ai`,
`quest_site` and `abstract_town`. An `#include` of a header that is read already takes nothing from the memory and never changes an order.
Tried without success, in all three: the own header at its place in the alphabet, and one class named earlier. In `quest_site` and
`abstract_town`: each of the unit's other headers and 28 library headers in front. In `adventure_ai`: all its library headers in front,
and `creature.h` in front of `creature_array_wrapper.h`. What stands there now is flagged.

## The units

| Units | |
|--:|:--|
| 369 | of 640 have two classes in a known order, or a mark |
| 240 | are right as they are. 186 units have conditions that can be calculated; 57 of them fulfil all, and chance gives 58, 5 more or less |
| 121 | are wrong, and one state gives everything: the order, the marks, the checksums, and the same code in every function |
| 8 | are open |

What the states of these units are made of, as one run of the command finds them:

| Units | The change |
|--:|:--|
| 96 | one class of the game named once more: `class t_x;` between two `#include`s |
| 6 | a few plain names in one place |
| 19 | two to six such changes |

For 64 of them more than one random state in ten would do.

### Open

| Unit | Conditions | What is known |
|:--|--:|:--|
| `mana_leech` | 13 | in the source since 26 December: a flagged row of typedefs |
| `army_dialog` | 12 | the same |
| `town_window` | 14 | the same, with two plain names |
| `kingdom_overview_window` | 15 | the same; the row in front of `abstract_adventure_map.h` needs no plain names |
| `attack` | 23 | the same, with twelve plain names |
| `adventure_frame` | 51 | open. A row at the end of the `#include`s leaves the ten classes that headers name earlier |
| `battlefield` | 56 | open: left to the table of the forced link, see below |
| `adventure_ai` | 7 | see below |

In `army_dialog` and the six behind it nearly all classes are made together at the end of the file, by the bodies of templates.
No declaration can stand between them there, so chance has to put 12 to 56 pairs right at once. That says nothing against the
source: these groups were compared with seven editions of the game and are right.

What solves them is one typedef for each class of the conditions, in one place behind the `#include`s and in the order that the
original shows: `typedef t_bound_handler_1<t_army_dialog, t_button*> t_named_class_1;`. Such a row takes 1,200 to 3,200 of the 4,096
keys, so it fits. In `army_dialog` the row alone is enough. It is a lever, 10 to 20 lines that nobody would write; but it says what to
look for: something in the original that names all these classes once, in this order, before the functions use them.

**`battlefield`**: `_Construct` of a `t_screen_rect` stood behind `copy_backward` of the castle's models, since only `set_transparency`
asked for it. With `#include "rect_list_cache.h"` it stands where the original has it, and no function changes. Tried without success:
`rects.insert(rects.end(), rect)` for `push_back` (the compiler expands `insert` then, and two functions of the object are gone).

Its type information and adjustors are left to the table of the forced link: 71 sections stand elsewhere (44 and 27; 66 before the
include), and no natural form was found. Tried, 26 December 2026, so that nobody does it again:

- the own header at its place in the alphabet: two functions of the object are gone, three stand elsewhere, 54 sections;
- each of 20,371 classes named once more in front of an `#include`, calculated: at best 17 of the 56 conditions stay broken, 25 in
  the middle, as chance gives; `homm4 order --states` finds no state either;
- one amount more in front of all classes that the templates make at the end, or two amounts with a border anywhere: 13 and 10
  of the 33 conditions among them stay broken. So it is not one step that is missing there: the blocks of the pools fall elsewhere;
- a row of typedefs behind the `#include`s, calculated and recorded (the calculation gives the recorded key of each class of the row):
  44 typedefs take 85 keys each, and four classes that `battlefield.h` makes itself (`t_combat_flinch`, `t_handler_base_1<t_combat_creature&>`,
  `t_battlefield`, `t_handler_base_2<t_counted_ptr<t_combat_creature>, t_map_point_2d>`) have to lie between its parts, 454, 1,140, 260,
  273 and 314 keys apart at least. Of 60,585 sets of one to three classes named in front of the own header 4 do that, and each still needs
  a typedef of `t_abstract_function_1<void, t_combat_creature&>` among the `#include`s. That is three stopgaps for one unit, so none was written.

Two things that the calculation of a state does not know, found on the way: a table that grows by a quarter (8,008, 10,012, 12,516,
15,648 and 19,560 bytes here) is taken right behind the 72 bytes of the class that fills it, so one class more in front moves each of
these requests to the class before; and the first `namespace {` of a source takes seven requests of its own, its end two.

**`adventure_ai`** has two pairs of classes that lie in the precompiled header, and they are wrong. They stand as with us in six
of the seven other editions, so this does not refute `<string>` as the only header there. For Complete `basic_ios` has to lie
13,100 to 16,072 bytes into the 16 KB that the key covers; with us it lies at 252. Six or seven typedefs in front of `<string>`
do that. So does one of `<functional>`, `<iosfwd>`, `<limits>`, `<math.h>`, `<memory>`, `<stddef.h>` or `<utility>` there. `<stddef.h>`,
`<iosfwd>` and `<utility>` are read by `<string>` anyway: they add no name and move no other unit. Up to 24 `#define`s, some
`#pragma`s and 55 lists of `/D` do not do it.

**The choice for the last step:** `#include <stddef.h>` in front of `<string>` in `precompiled.h`. On the copy it puts the two
pairs right and changes no function of any unit. The rest of the unit, eight pairs, needs small changes in its own source.

## Looked for, and not there

So that nobody does it again:

- **A header that names `t_window` earlier, for `adv_dwelling`, `adv_ferry` and `adv_shrine`** (26 December 2026). Nothing shows one.
  No header that `adv_dwelling.cpp` reads in front of line 15 of `adv_dwelling.h` names a window, and 2002 has no function of a class of
  these 54 headers with a window in its signature. What the three units say of their order is 3, 2 and 1 conditions between classes
  that our text makes 7 to 66 KB apart: by the calculation `t_window` named earlier fulfils them at 29 of 172, 86 of 410 and 60 of 174
  places, which is chance, and the places that do it for all three (`screen_point.h`, the start of `streambuf_operators.h`,
  `map_point_3d.h` to `counted_ptr.h`) have no use for a window. `t_adv_dwelling::read` (`0x0043cae0`) is the original's with 59 of
  the 64 numbers of symbols in front of it, so any declaration more does it and it is no witness. Its flagged line stays for that function.
- **`t_mirror_spell_handler` in front of `t_mirror_spell_action` in `magic_mirror.h`** (26 December 2026). Refuted: the two adjustors
  stand handler first in 1.0, 2.2 and Complete and action first in 1.1 and in the Traditional Chinese 3.0, so the pair turns, as our
  text expects of classes 8 KB apart (ours lacks 0.8 KB for the other order). Chance, for the table of the forced link.
- **`adv_shrine`, a weak lead:** `t_adv_shrine` lies below `t_random_adv_shrine` in 1.0, 1.1, 2.2, Complete and the debug build of 2002
  (not in the Traditional Chinese 3.0). Our text makes `bitset<188>`, 52 KB, between the two, inside of `t_adv_shrine`. With
  `creature_stack.h` in `adv_shrine.h` the set is complete before, every function stays exact and the unit's order is the original's,
  in the debug object, too; with `creature_array.h`, which reads the same header, it is not, because a block of a pool falls between
  the two classes. They lie 5.5 to 13 KB apart then, where five equal draws happen once in five to ten times. So no include was written:
  `hero.h` there gives 5 numbers too many in front of `k_tile_size` against 2002, the two smaller headers bring no number at all, and
  the 8 initializers that only 2002 has (17 to 20, 23 to 26) are those of `<iostream>`, as in 52 other units.
- **One change that puts many units right.** 3,410 changes of our headers were calculated: one, two or three names more, one
  fewer, no include guard. The best one with many readers puts 15 of 38 units right where chance gives 8. Among so many trials
  that is chance, too. Without any guards 53 of 185 are right.
- A number of names in front of everything, or a folder of `INCLUDE`, that stands out.
- A set of includes with the numbers of initializers of 2002 that brings the order nearer.
- Habits of the authors that hold in all headers: the order of need, declarations directly in front of their use, typedefs of
  caches, friends.
- **GameSpy's four files as they are published**, for LINK's choice among equal functions (26 December 2026). `darray.c`, `hashtable.c`, `gserver.c` and
  `gserverlist.c` in all 300 combinations of their versions and in all 840 orders with the three known files give at most 393 of 758 choices,
  one to three of them or none 384. A list that is right gives 758, and the same calculation finds it when we hide it ourselves. This holds for
  the list of main bd5e080c2 with the original's order inside the objects; it was not combined with the open dropped functions.
- **The number, the place or the kind of the entries that LINK's list lacks**, read from its choices (26 December 2026): neither the number at GameSpy's
  place in steps of 1, nor any border between objects, nor a further library object. [Why](../reference/linked-objects.md#what-the-libraries-dropped).
- **An option of the stock LINK that changes only the choice among equal functions.** Tried on a small program
  of 5 objects with 16 groups of equal functions. `/OPT:REF` with `ICF` and 1 to 9 passes, `/ORDER` with the program's own order or with the names
  of the other copies, a `.def` file, `/MERGE`, `/FORCE`, `/VERBOSE` and others leave all 16 choices as they are. The order of the objects changes them, and the program shows that order. `/OPT:NOREF`
  changes them, but keeps what nobody uses. `/INCLUDE` with a dropped function changed one: its copy takes part then. So it can only help
  where the original kept a copy that we drop.
- **A form of the includes that puts `scrollbar` or `spellbook_window` right** (26 December 2026). `scrollbar`: the own header in each
  place, each header in front of it, one or two classes named in front of any include, one header moved, 60 small headers more: about 660
  forms, one thing wrong at best. Its five classes of the cache are made in one line, and their distances allow the original's order
  with no shift of the whole. `spellbook_window`: about 2,000 such forms; eight classes that the bodies of templates make at the end of
  the file have to stand in one order. Both have a flagged state now ([the list](../cleanup/levers.md)).
- **For `abstract_adv_actor`, `campaign_file_header` and `dialog_network_setup`** the same forms of includes and class names (26 December 2026);
  the first two have a flagged row of names now, in the order that the original shows, the third a calculated state of five plain names.
- **Invented functions in GameSpy's four unknown files, with lengths chosen so that LINK chooses right** (26 December 2026). Their number,
  lengths and relocations were taken as free: all at GameSpy's place, lengths in steps of 16 as the compiler writes them. No list was found.
  A search that changes one key at a time reaches 445 of 758 choices with 100 such functions, 405 with 300, 514 with 1,000 and 490 with 3,000;
  one that keeps the top of the sort 420 with 128; a walk through LINK's sort that leaves every new key open until a comparison needs it
  stops in the run of the 16-byte functions. Why a few hundred are not enough:
  - The choices hold 1,411 bits, a new function at most 12.7, so 112 are the least if every bit could be used. Most of the bits belong to
    functions of 16, 32 and 48 bytes with no or few relocations. LINK's sort cannot cut between two neighbouring keys; it takes such a part
    apart from both ends (16/0 and 16/1: 2,285 entries in about 600 steps), and a new function in there has one choice left, which of the
    two keys it has. That makes about one new function for each choice to be turned: a thousand, not a hundred. An estimate, not tried.
  - Two choices cannot be reached from GameSpy's place at all, see
    [the first cut](../reference/linked-objects.md#what-the-libraries-dropped).
  - Open: whether about a thousand do it. The choice stays with the table of the forced link.
