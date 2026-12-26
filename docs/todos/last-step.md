# The last step of the link

When every function, table and variable of our program is the original's, some of them still stand in another order inside of
their units. This is the plan for that rest: what decides the order, what has to be settled first, and what is then done unit by
unit. The law behind it is explained in [What the order of code and data
says](../matching/README.md#what-the-order-of-code-and-data-says) and [A state of the
compiler](../matching/README.md#a-state-of-the-compiler).

In short:

1. The place of type information, adjustors and marks follows from how much memory the compiler had used when it met each class.
   So it depends on every name that stands in front, in the source and in all headers that it reads.
2. Of 640 units 369 have such an order that the original shows. 250 of them are right as they are. For 110 of the other 119 a
   small change is known that gives everything at once, compiled and compared. 9 are open.
3. All these changes are choices and no findings, and any change of a header breaks them again. So they are made last, in one
   go, after everything else has stopped moving.

The numbers are those of 26 December 2026. `homm4 order --states` gives them for the present source; its table is
`build/order/states.tsv`.

## What differs, and which law decides it

| What | Where | Law |
|:--|:--|:--|
| type information (`??_R0` to `??_R4`) | .rdata, .data | the class with the highest key first (the key: bits 2 to 13 of the address of the class) |
| adjustors | .text | the class with the lowest key first |
| marks: one byte in `??_R3` of a class | .rdata | of the classes that have `t_uncopyable` twice among their bases, the one with the lowest key is called ambiguous |
| an adjustor too many, 16 bytes in `castle_gate` | .text | LINK merges equal adjustors only when their checksums agree, and the checksum depends on their order in the object |
| 32 bytes of filler too many | .text | not traced. They stand behind library functions of odd length, so they should follow LINK's choice among equal functions |

By `homm4 link-diff --laid`, which puts each thing at its place and so leaves the order out, 22 bytes in 17 places are wrong:
the marks, two bytes of `castle_gate`, the lengths in the header, and four of a game date that has been settled since.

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
   type information in another order. [The reason is one name, `DATA`](../matching/README.md#the-precompiled-header). So the macro gets
   another name, and then our objects have no trace of our claims, as in the original. That is the first step after the freeze.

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

Free at any time are comments, empty lines, indentation, `VA(...)` and `DATA(...)`, documents and tools, and `config/` but for
the options of the units. A name that turns out wrong later can still be changed. Then every unit that reads it has to be
calculated and compiled again: one unit for a name in one source, nearly all for a name in `counted_ptr.h`.

## The steps

1. Everything above goes in, and then nothing that is frozen changes any more.
2. The macro `DATA` of `va.h` is renamed to `DATA_AT`, in the sources (340 files), the scripts that read the claims, and the
   pages. All 661 objects are compared before and after, and the whole proof of the source branch is run; its exact build needs
   no `va.h` then. The states are calculated after this step, not before.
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

## The units

| Units | |
|--:|:--|
| 369 | of 640 have two classes in a known order, or a mark |
| 250 | are right as they are. 186 units have conditions that can be calculated; 67 of them fulfil all, and chance gives 57, 5 more or less |
| 110 | are wrong, and one state gives everything: the order, the marks, the checksums, and the same code in every function |
| 9 | are open |

What the states of 108 of these units are made of, as one run of the command finds them:

| Units | The change |
|--:|:--|
| 77 | one class of the game named once more: `class t_x;` between two `#include`s |
| 1 | the same with a class of Windows or the library |
| 16 | a few plain names in one place |
| 14 | two to four such changes |

For 53 of them more than one random state in ten would do. The other two of the 110:

- **`scrollbar`** reads a header more in the original. A class that could have the mark lies below the two that it writes, and
  with us it knows no other one. With `button_cache.h`, `bitmap_group_cache.h`, `dialog_box_cache.h`, `animation_cache.h` or
  `scaled_animation_cache.h` a state gives everything. `combat_object_model_cache.h` and `pointer_cache.h` bring no such class.
  Nothing says yet which one it was.
- **`mana_leech`** needs five changes, and the search needs `--seconds 300`.

### Open

| Unit | Conditions | What is known |
|:--|--:|:--|
| `abstract_adv_actor` | 9 | the calculation finds states only with declarations that open a scope, and none of eight stood the test of the object |
| `spellbook_window` | 10 | one or two states in 300 seconds, and none stood the test of the object |
| `army_dialog` | 12 | up to 10 conditions hold together |
| `town_window` | 14 | up to 10 |
| `kingdom_overview_window` | 15 | up to 11 |
| `attack` | 23 | up to 18 |
| `adventure_frame` | 51 | up to 14 from the front |
| `battlefield` | 56 | up to 22 from the front |
| `adventure_ai` | - | see below |

In `army_dialog` and the six behind it nearly all classes are made together at the end of the file, by the bodies of templates.
No declaration can stand between them, so one state has to put 12 to 56 pairs right at once. That says nothing against the
source: these groups were compared with seven editions of the game and are right. What helps is every handler of these units
that is proven or refuted, and a search that also changes names between the functions.

**`adventure_ai`** has two pairs of classes that lie in the precompiled header, and they are wrong. They stand as with us in six
of the seven other editions, so this does not refute `<string>` as the only header there. For Complete `basic_ios` has to lie
13,100 to 16,072 bytes into the 16 KB that the key covers; with us it lies at 252. Six or seven typedefs in front of `<string>`
do that, and so do `<functional>`, `<limits>`, `<math.h>`, `<memory>` or `<utility>` there. A header makes names known and moves
nearly all units; typedefs that nobody uses move no other unit. Up to 24 `#define`s, some `#pragma`s and 55 lists of `/D` do not
do it.

**A proposed lever, not decided:** six typedefs in front of `<string>` in `precompiled.h`. With them, and three small changes in
its own source, `adventure_ai` has everything (compiled). It would be the only invented text in a header, for one unit. It stays
out until the owner of the project has seen the list of all levers of this step, and until then the unit counts as open.

## Looked for, and not there

So that nobody does it again:

- **One change that puts many units right.** 3,410 changes of our headers were calculated: one, two or three names more, one
  fewer, no include guard. The best one with many readers puts 15 of 38 units right where chance gives 8. Among so many trials
  that is chance, too. Without any guards 53 of 185 are right.
- A number of names in front of everything, or a folder of `INCLUDE`, that stands out.
- A set of includes with the numbers of initializers of 2002 that brings the order nearer.
- Habits of the authors that hold in all headers: the order of need, declarations directly in front of their use, typedefs of
  caches, friends.
