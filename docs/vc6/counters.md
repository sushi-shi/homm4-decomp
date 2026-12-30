# What stands in front: the three counters of the first pass

The first pass reads everything in front of a function before it reads the function, and three things of the result follow from how
much that was. Each has a counter of its own, and a declaration that moves one of them may leave the others alone.

| Counter | What it counts | What follows from it | How a difference shows |
| --- | --- | --- | --- |
| **names** | every symbol that is declared | the list of 64 in which the second pass meets a variable, and with it the order of loads, of equal groups and of places in the frame ([regalloc.md](regalloc.md#how-many-symbols-stood-in-front)) | a function turns with a period of 64 |
| **numbers** | `$S`, `$E`: static members of classes, objects with a constructor, local statics with a guard | the name of a guard, so without a precompiled header its place in `.bss` ([What .bss says](../matching/README.md#what-bss-says)) | a variable stands elsewhere among those of its unit |
| **memory** | what the pass takes from its heap | the order of the type information and the adjustors ([A state of the compiler](../matching/README.md#a-state-of-the-compiler)) | the order of the classes inside an object |

## What each declaration adds

Measured on 30 December 2026 with SP5 and the editor's flags. The probe reads `<string>`, then the declaration, then this:

```cpp
struct t_marker { t_marker(int); ~t_marker(); virtual void f(); int i; };
int g_marker;
int marker(int n) { static t_marker s_first(n); g_marker += n; return s_first.i; }
```

*Names* is how much later the number of `g_marker` is in `ilgl`, *numbers* how much later the guard `$S` of `s_first` is, *memory* how many bytes
further the record of `t_marker` lies (`homm4 order --states` records these).

| Declaration | names | numbers | memory |
| --- | ---: | ---: | ---: |
| a macro, `namespace`, `using`, `#pragma`, a header read again, the same declaration again | 0 | 0 | 0 to 84 |
| `extern int`, a constant, `static int`, a typedef, `class q;` | 1 | 0 | 64, a class 124 |
| a function: declared | 1 | 0 | 64 |
| each parameter of a function or a method, with a name or without one | 1 | 0 | 0, with a name 4 |
| the second function of a name | 3 | 0 | 84 |
| a function with its body, `inline`, `static` or neither | 2, and 1 for each parameter and each local | 0 | 64 |
| an enumeration | 1, and 1 for each value | 0 | 216, and about 52 for each value |
| a class with nothing in it | 8 | 0 | 460 |
| each data member, method, typedef or friend in it | 1 | 0 | 68 |
| a copy constructor in it, with or without an assignment | -2 | 0 | -100 |
| a method with its body, in the class or behind it | 3 | 0 | 68 to 92 |
| the first virtual function of a class | 4 | 0 | 332 |
| **a static data member** | 2 | **1** | 144 |
| a class template, whatever stands in it | 3 | 0 | 650 and more |
| an instance of a class template that is completed, with one static member | 13 | **1** | some KB |
| a `std::map<K, V>` that is completed | some hundred | **2** | 140 KB |
| a constant with a constructor | 1 and its class | **3** | 300 |
| the same with a destructor too | 9 and its class | **5** | |
| an inline function with a local static that has a constructor | 6 and the class | **1** | |
| an inline function with a local static number | 4 | 0 | 148 |
| `<string>` | 7,470 | 13 | 1.8 MB |
| `<afxwin.h>` with what it reads | 34,080 | 115 | 2.9 MB |

- **The names count what was declared, not how it was written.** The name of a parameter, an order, a comment and a macro do not enter. What does
  enter without a trace in any program is a declaration that nothing uses: a method that nobody calls, a friend, a typedef, a value of an
  enumeration, a prototype. So a function that asks for some names more says that some of those are missing, not which.
- **The numbers can.** Few declarations move them, and nearly all of those leave something else in the object: an initializer, a guard, an
  instance of a template. The debug build of 2002 has them for the game's headers.
- **A number is known up to its look-alikes.** The hash of the name takes the digits with the weights 1, 4 and 16 and a little, so `$S46`, `$S52` and
  `$S58` have one place, and half of all numbers share theirs with the one 6 or 60 further. The 900 numbers of three digits have 163 places, the 90
  of two have 42. So "9 fewer" and "51 more" are one answer, not two.
- **The memory is like the names**, only finer.

A control on a function of the game's: `get_town_type_name` of `town_properties` in the editor turns with the names alone. With 19 typedefs behind
the includes it stays as it is, with 20 to 45 it is the original's, and so it is with ten inline functions, ten prototypes with one parameter each,
an enumeration of 19 values or a class with 12 data members. 40 macros do nothing.

## Telling the compiler the count

The names alone can be told. In C1XX.DLL 12.00.8964 the number of the next name is one dword, `0xd7ba0` of the DLL. It begins at 21, behind
what the compiler knows by itself, and 31 places in the code take it and add 1. A precompiled header brings its own: at `0x4977f` the
pass reads 0x8f4 bytes of its state out of the `.pch`, that dword among them. A copy of the DLL that begins N later, or adds N behind that
read, numbers all names of the unit's own headers and text N higher. Nothing else follows from it: *numbers* and *memory* stay.

That is what [`homm4 names-in-front`](../reference/names-in-front.md) uses, for the units in which a function turns with the count and
nothing in the source can say it. A shift of the *numbers* or of the *memory* is not told by it: those are the kinds `bss`, `order` and
`mark` of [the exact link](../reference/exact-link.md).

## A function that falls when its unit reads a header more

A number has a name, but one function of the unit falls when the unit reads the header with the name. That does not speak against
the name, which stays: `homm4 names-in-front --write` brings the function back. It says that the unit has another number of names in front
than the original had, and something else in front is wrong too. If there is time to look for that, this is how. Three names of 30 December 2026 were such: `k_small_map_size` in `editor_adventure_map`, `k_original_game` in `adventure_map`, and
`k_combat_side_count` in two headers that `adventure_map` reads.

**First: how many names does the function allow?** The unit was compiled with 0 to 63 constants behind its includes, before the change:

| Function | Exact with so many names more, modulo 64 |
| --- | --- |
| `import_text` 0x54be90 of the editor | 0 to 3, 5, 6, 24, 61 to 63 |
| `choose_next_month_creature` 0x4d8ef0 | 0, 1, 17 to 19, 22 to 30, 35, 43 to 53, 62, 63 |
| the same function, the Chinese edition with its compiler | 0 to 11, 15, 16, 26 to 29, 31 to 37, 57 to 63 |
| both editions | 0, 1, 26 to 29, 35, 62, 63 |

**Which names count?** Only those in front of what the function meets by its number. For `import_text` these are among the marks
from `k_timed_event_tag` to `k_prologue_info_tag`: constants in front of them turn it, behind them they do nothing. For the other one they are
the statics of `get_respawn_as_land_creature`. A header that the unit did not read before counts 1 for itself, even an empty one.

**Then: what stands in front without a use?** Each of these has a reason of its own, and together they give a number that is allowed:

| Unit | Change | Names |
| --- | --- | ---: |
| `editor_adventure_map` | reads `map_size.h` for the name | + 10 |
| | `installed_expansion.h` reads `expansion_version.h`: 22 of the 26 files that read the one read the other too | + 6 |
| | `editor_event_lists.h` is gone: the source uses nothing of it, its two functions with the same names are its own | - 19 |
| `adventure_map` | reads `expansion_version.h` for the name | + 5 |
| | `combat_context.h` and `combat_escape_data.h` read `combat_side.h` for the name | + 5 |
| | `dialog_teleporter_entrance.h` is gone: the source uses nothing of it | - 942 |
| | `other_side()` stands in `report_combat_results`, which alone calls it and has it in 2002 too, not in `combat_side.h` | 0 |

So the first stands at - 3, which is 61, and the second at - 932, which is 28. With `other_side()` in the header it would be 32, which
Complete does not allow.

**A second witness for `other_side()`:** `leech_impact` 0x777150 of `mana_leech` reads `combat_side.h` through `battlefield.h`. With the function in that header it
was another one in the Chinese edition, and without it it is the same: there it does not allow 3 to 11 names more. The other functions of
the 107 units that read one of the four headers stayed as they were, with both compilers.

One number in six fits `import_text`, one in seven both editions of `choose_next_month_creature`. So the numbers agree with
these changes, and do not prove them.

## The number of the scope

The name of a local static has the number of its scope behind it: `?$S47@?4??compute_height@...`. VC6 counts the scopes of a function as it
reads them, and one that is closed again keeps its number. So the place of such a variable in `.bss` tells of blocks that leave no code.

| In front of the static, or around it | Number |
| --- | --- |
| nothing, calls, objects with a destructor, `;`, `((void) 0)`, `a ? b : c` | `?1` |
| each `{ }` | + 1 |
| each `if`, with or without a block | + 2 |
| each `else`, `for`, `while`, `do`, `switch` | + 1 |

So `if (a) b;` in front gives `?3` and `if (a) { b; }` gives `?4`. A message that a macro takes away as `if (false) ...` gives 2 more, one that
leaves `((void) 0)` none. For `for (int i...)` without a block and for `for (i...)` it is the same.

All 92 local statics of inline functions in the map of 2002 have the same scope with us, and nearly all of them stand in scope 1.

## A unit with MFC and one without

`<string>` ends at 13, so the first guard of a unit is `$S14`. MFC's headers of `stdafx.h` bring it to 212. The hash of a name of two digits is
another one than that of a name of three:

```
 place in .bss    15 ........ 184        326           953 .. 994
 (of 1,024)       $S100 to $S999         k_tile_size   $S10 to $S99
```

Every unit whose headers complete one of the pointers `t_copy_on_write_ptr` has guards that belong to no function, only `_$S243`. Their place depends
on nothing but the number, and `k_tile_size` is proven. So eight bytes in front of `k_tile_size` say that the unit read MFC, and none say that it did not:

| Unit of the editor | first variable of the original | so |
| --- | --- | --- |
| `editor_campaign` | `k_tile_size` 0x83a710 at the start | no MFC |
| `editor_garrisoned_adv_object` | the registration 0x83a758 at the start | no MFC |
| `editor_ownable_garrisoned_adv_object` | the registration 0x83a7b8 at the start | no MFC |
| `editor_town` | the registration 0x83b5d8 at the start | no MFC |
| `campaign_doc`, `campaign_editor`, `child_frame`, `elevation_tool_options_dialog`, four of the `obstacle_*` windows | eight bytes behind the start | MFC |
| `obstacle_paint_brush_list` | `k_tile_size` 0x848f10, eight bytes behind the start | MFC, though our text needs none |

`stdafx.h` stood first in every source of the editor because we had put it there. 91 sources need nothing of MFC and do not read it now. Three more need
none and keep it: `obstacle_paint_brush_list` by the table, `obstacle_paint_brush_layer_entry` because the other three sources of the brushes read it, and
`map_sizes` because the initializer of `<string>` that the startup table has for it comes from nothing else. With that `t_editor_adventure_map::read` (0x54fdd0) is exact, and no function of these units changed otherwise. The order of the classes neither speaks
for it nor against it: 104 of the 143 pairs that these units show stand right either way.

## Which headers could be missing

Every header of both programs, of the C++ library and of MFC was measured by itself: what it adds to the three counters behind everything that it
reads (30 December 2026, 1,122 headers). The sums over a list of includes agree with a real compile to 2 names of some thousand for most units, and the numbers
exactly. Where the containers come first in another order, some instances count elsewhere and the names are off by up to 1,100, so only a compile decides.
With the table one can ask, without compiling, which include more or less gives each unit what it needs and breaks no other. Two answers:

**`town_properties`** needs 20 to 45 names (modulo 64) and 0 or 6 numbers more. The text of the two functions was asked first: ten spellings turn nothing, their length in the
debug build is that of 2002, and the guards `$S14` and `$S16` stand where the names of the two functions put them, which they would not with the names exchanged. Of 1,095 headers 187 in its own source do that, so a line there proves nothing.
Of the edits to a shared header only a few leave all others right.

**The common header.** The editor has no precompiled header and reads `precompiled.h` as text, so a header more in it moves only the units that do not read it
themselves. It is the one place where a single plain change is enough: of 4,096 sets of the library's containers and their like 72 fit in the calculation, and the plain ones are
`<map> <vector>` with or without `<list>`. Compiled, with `<string>`:

| in `precompiled.h` | `get_town_type_name`, `get_alignment_name` | `set_properties` | `read` 0x44caf0 | `get_flag_animation` | `basic_ios` in the game, 13,100 to 16,072 |
| --- | --- | --- | --- | --- | ---: |
| `<stddef.h> <string>`, as it was | no, no | yes | yes | yes | 13,660 |
| the same with `<map>`, or with `<vector>` | one of the two | yes | yes | yes | 13,660 |
| **the same with `<map>` and `<vector>`, with or without `<list>`** | **yes, yes** | yes | yes | yes | 13,660 |
| the same with `<list>`, `<map>`, `<set>`, `<vector>` | yes, yes | yes | no | yes | 13,660 |
| `<list> <map> <string> <vector>` | yes, yes | yes | yes | yes | 9,176 |
| `<vector> <string> <map>`, also with `<list>` | yes, yes | no | yes | yes | 13,648 |
| the same with `<algorithm>`, `<map>` and `<vector>` | no, no | no | yes | no | 13,660 |
| the same with `<algorithm>` or `<bitset>` alone | yes, yes | yes | yes | no | 13,660 |

It stands in the source as a [flagged lever](../cleanup/levers.md) since 30 December 2026, not as a finding. Of the seven plain containers no single one and of the 21 pairs only `<map> <vector>` fits, but by the calculation one set in 57 does so by chance, and a
line in `town_properties` itself is as good an explanation. A second witness would settle it. Both programs were built and linked with the two on 30 December 2026: the editor
has 14,300 of 14,301 functions exact and 2 bytes of its forced link are left instead of 10, the game keeps all functions and its image. The tables of the exact links are no witness:
in the game they get shorter for 57 units and longer for 57. The order of the classes is none: over 62 pairs of the shared units the lists give 36 to 47, and `<algorithm>` is among the best.

## Numbers inside of a source

A number that is spent behind the headers shows where the text of a source differs. Two witnesses give the original's numbers there: the initializers
`_$E` of the map of 2002 (`homm4 debug-map --numbers UNIT`, "Ours are from the text of ..."), and the places of the guards in `.bss` of the editor.
A completed class with one static member or an inline function with a static takes a number where it stands and leaves nothing else, so its
**place in the source** shows there and nowhere in the code.

`map_renderer` was solved so. Its guards, in the order of the text, and what each has:

| Guard in | ours before | 2002 | the editor's `.bss` allows | now |
| --- | ---: | ---: | --- | ---: |
| `t_shroud_bitmap::init` | 39 | 39 | 39, 45, 51 | 39 |
| constructor of `t_border_frame_layers` | 41 | 42 | 41 to 43, 46, 49 | 42 |
| constructor of `t_margin_texture_layers` | 43 | 44 | 38, 40, 44, 50 | 44 |
| `get_internal_map_list` | 47 | 48 | 47 to 51, 53 to 57 | 48 |
| `compute_tile_passability_info`, only in Complete | 50 | | 49 to 51, 53, 55 to 59 | 50 |
| `draw_tile_passability` | 51 | 50 | 48, 49, 51, 54, 55, 57 | 51 |
| `dirty(t_screen_rect const&)` | 54 | 55 | 51, 53, 56, 62 | 54 |
| `dirty(t_clip_list const&)` | 56 | 57 | 52, 53, 58, 64 | 56 |

2002's numbers, with the one that Complete's new static takes, satisfy all eight. Ours spent number 49 on `get_shroud_texture()`, an inline function with a
static, which stood among the functions that draw. It belongs directly behind the class that it returns, in front of the frame of the map, and there it stands
now. **Open:** two numbers more between `draw_tile_passability` and `dirty`: a completed `std::map` or `std::set`, or two inline functions with a static,
that nothing uses. With them all eight guards stand in the original's order.

In `abstract_adventure_map` the editor's six known variables stand at their addresses with one shift alone, 1 more in front of
`apply_height_map` (of 2,545 shifts tried 1, 1,107 and 1,161 do it). The headers that the unit shares with `draw_terrain`, `transitions`, `transition_mask`,
`transition_calculator`, `draw_adventure_tile` and `metatile_map` do not hold it, since those have all numbers of 2002. So it is one completed
`t_copy_on_write_ptr` or one inline static in the text of the unit, and nothing names it.

**A forced shift is not a real one.** `symbols` of `homm4 vc6 states` moves the numbers of the variables alone, and real declarations move those of the functions
behind them, too. For the two functions of `town_properties` both give the same answer. For `read` of `map_window` they
differ, so a set from a forced shift is a hint, and only a compile decides. It also matters where the declarations stand ([below](#the-headers-of-the-toolkit)).

## The headers of the Toolkit

The first object of the program asks for the Toolkit's library behind `<string>`, so the original's `stdafx.h` read the Toolkit's headers, and since
30 December 2026 ours does ([where they come from](../reference/editor-libraries.md#the-toolkits-headers)). They bring the names at the end of
`stdafx.h` from 75,852 to 97,322 and the numbers from 210 to 449. Before that a header of ours with what the editor uses stood there.

**The names agree, and that says little.** `read` 0x5e4ac0 of `map_window` is the only function of the 98 sources with `stdafx.h` that asks for more than a few of
the 64 distances. Compiled with 0 to 63 typedefs behind the Toolkit's headers, it is the original's with 23 of them. The function
`save_undo_state` 0x469a80 excludes one distance and `on_adv_object_moved` 0x433600 two. Names in front of `map_window`'s own text, modulo 64:

| `stdafx.h` | names | modulo 64 | `read` |
| --- | ---: | ---: | --- |
| the five components, with `<afxdtctl.h>` | 116,265 | 41 | no |
| **the five components, without it** | 115,917 | 13 | **yes** |
| the same, also without `<afxdisp.h>` | 115,854 | 14 | yes |
| the five components, 7.01 with the Pro edition's blocks but with the lines that 7.01 added, and `<afxdtctl.h>` | 116,275 | 51 | no |
| the plain edition of 7.01 and `<afxdtctl.h>` | 115,623 | 39 | no |

`<afxdtctl.h>` stood in our `stdafx.h` for the number of names alone: one function in the window of the small map asked for that or for `<afxdisp.h>`. With the
real headers it does not ask any more. A sixth component changes the count by any number, and of 43 that compile about half would do. So the five are the
plain choice, those that the editor uses, and nothing more is claimed for them.

**An earlier answer is withdrawn.** With typedefs at the end of our own header, which `map_window` reached only through `main_frame.h`, 16 and 40 names more
were right and nothing else. The Toolkit's real headers stand in front of all others, so that answer held for its own place alone.

**The numbers do not agree, and nobody knows why.** The whole `.bss` of the 23 units with `stdafx.h` that have guards was laid out for each sum from 100 fewer to
100 more. With ours 61 variables stand at the original's distance from each other, with 4 more 70, and more than half of the 201 sums give more than ours. Of
the 11 guards in functions whose names are proven, constructors and handlers of MFC, 4 stand between the right neighbours, 6 with one more and 9 with 168 more. No sum
satisfies all: most guards stand in functions whose names are ours, so either names are wrong or a unit has another number of its own. One name of a
variable is now certain, `s_class_string`: of 108 names for the text of a window's class it is the only sensible one that puts all five on the right side of `k_tile_size`.
