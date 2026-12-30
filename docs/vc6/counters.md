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
- **The memory is like the names**, only finer.

A control on a function of the game's: `get_town_type_name` of `town_properties` in the editor turns with the names alone. With 19 typedefs behind
the includes it stays as it is, with 20 to 45 it is the original's, and so it is with ten inline functions, ten prototypes with one parameter each,
an enumeration of 19 values or a class with 12 data members. 40 macros do nothing.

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

**What the numbers of the windows say is not known.** The first object of the program asks for the Toolkit's library behind `<string>`, so the real `stdafx.h`
read the Toolkit's headers, which we do not have. Each class of MFC's kind has one to three static members, so the guards of all units with
`stdafx.h` have numbers that are some hundreds too low with us, and their names say nothing until that sum is known.
