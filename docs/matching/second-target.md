# The second target

Many texts give the same machine code. A function at 100% is one of them, not necessarily the one that the authors wrote. The Traditional
Chinese edition of 3.0 can tell some of them apart: the localizer linked Complete's source with another compiler, Visual C++ 6.0 as it
was released (RTM, build 8168). Complete was made with Service Pack 5 (build 8966).

```
                    SP5                            RTM
 our source ----------------> object    our source ----------------> object
                                |                                      |
                        equal?  |                              equal?  |
                                |                                      |
 the original's  -----------> Complete  the original's  -----------> the Chinese program
```

A source that gives both programs is much more likely to be the original one.

## Once in a checkout

```sh
homm4 init --cht-exe FILE                                       # the Chinese heroes4.exe, 6,942,720 bytes
nix build .#second-toolchain -o build/second-target/toolchain   # three files of the compiler, laid over the headers of SP3
```

The first run pairs the functions of both programs, which takes about two minutes. 24,440 of 24,672 have a pair, 22,398 with the
same code. What the programs do not tell by themselves stands in `config/retail/second-pairs.tsv`; the first lines of that table
say how a pair gets there. Equal bytes are not enough: 12,412 exact functions have code that the Chinese edition holds more than
once.

## Reading it

```sh
homm4 second-target town_window                    # at most 12 units
homm4 sema diff 0x008b2b60 --second-target --asm   # one function; every view of `sema diff` works
```

```
[second-target] town_window: 370 of 373 functions are the same, 2 only with Complete's own compiler
  address      here   there  code   function: what
  0x8b2b60  100.00   99.93  0.999  ?town_menu@t_town_window@@...: code
```

`here` is our score against Complete, `there` against the Chinese edition. A function with 100.00 in the first column and less in
the second one is worth a look. `code` says how alike the two programs are at this place: at `same` the difference is ours, far
below 0.5 the pair may be wrong. Where the program has exactly our code at another address, the line says `ours stands at`: then
it is wrong.

**Is it the localizer's change?** Then no text can be equal in both. The signs:

| What differs | Example |
|---|---|
| a constant (`number at +0x192: 0x10, there 0x12`) | a font size of 18 for 16 |
| the same number in several functions of a class | `t_font` has 0x1c bytes there, 0x18 in Complete |
| the line number of an assert, one less | five functions of `army_mover` |
| a call that neither Complete nor the debug build has | `get_direction_offset` in `check_water` |
| a text is larger or has no shadow | `t_spellbook_window::create_spell_icons`: with a font 4 higher for the name of the spell and `set_drop_shadow(false, ...)` for it our text is the same there |

The rest of such a function can still be judged. Write the change into a copy that is thrown away and compare again. In
`t_game::initialize` 0x73ce40 the localizer loads one more file, `data/x2t.h4r`, when `data/storm.h4r` is missing. With these lines
our text is exact there, so every statement around them is right, and what Complete still lacks is only cost.

**What the two compilers show.** Both have the same back end, but RTM keeps more of the text:

| Text | With SP5 | With RTM |
|---|---|---|
| a copy constructor written by hand, or the compiler's own | the same code | other code |
| `T x = T(a, b);`, `T x(a, b);` | the same code | a member stays in the frame |
| `T list[] = { a, b };`, `{ T(a), T(b) }` | the same code | a temporary for each element |
| `x += y`, `x = x + y` in an inline function | other cost, often without effect | the other cost decides otherwise |

**What it does not prove.** Both compilers take nearly the same prices for an inline call. A statement with the right cost suits
both, whether the original had it or not. Two examples: an assert in `t_abstract_adventure_map::get_screen_point`, and `layer`
directly in front of `first_layer` in `create_animation_window`, were each exact with both compilers, and the debug build
contradicts them: it has no assert there, and it constructs the unused `offset` between the two. So look at `homm4 sema shape` as
well. What it leaves open the two compilers may decide: `layer`, `offset`, `first_layer` has the distances of the debug build too,
and is exact with both. An assert that the debug build does not have is a dummy statement and stays out.

The command does not compare the exception tables, and it passes over a field where nothing says what its place there is.

## The 1.0 of March 2002

A Russian 1.0, linked on 7 March 2002 with Complete's own compiler (build 8966). Size and hash stand in
[retail-versions.md](../reference/retail-versions.md). It is no target, since the game changed for nine more months. But a
difference between it and our code comes from the source or from the state that the source leaves behind, never from another
compiler. So it answers a question that the Chinese edition cannot: is the text that we do not understand older than the add-ons?

**What is different in it.** It was compiled with `/Gr`: a function that is no member takes its first two arguments in ECX and EDX.
The other flags are the same as far as we have tried them. So compile the unit with its usual flags and `/Gr` as well, and
compare the function with the program, addresses left out. Many members of classes stand at other offsets, and flags of a cell
have other bits (0x20 for 0x40 in `mark_gate`).

It was also compiled without the precompiled header, so its uninitialized variables are sorted by
[a hash of their names](README.md#names-and-scopes-from-the-programs-without-yu). That tests our names, in all units.

**Finding a function.** There is no map and no command. Begin with a function that has a string or a known caller: the functions
of a unit follow each other in the same order as a rule, so the neighbours of one pair are the next pairs. Otherwise compare
constants and the order of the calls.

**First give our source the inline functions of 1.0.** One that changed after March 2002 is copied into every caller, moves the
registers there and hides what matters. In `update_text_and_creators` it was `t_adventure_map::get_local_player`: in 1.0 the players
stand in a vector (at 0x5d8, its first pointer at 0x5dc) of elements of 12 bytes with a plain pointer at +8, and the number of the
local one at 0x240. With that body, for the comparison only, the function went from 0.67 to 0.9994 of equal instructions. Do the same
with signatures: a parameter that Complete added is one push more at each call. Look at the first instructions that differ, read in
1.0 what the copied function does there, and change nothing else in the caller until that is equal.

**Reading it.** Look only at the place that is open in Complete.

| At the open place, 1.0 has | It means |
|---|---|
| the code of Complete | the text is from before March 2002. All that both share around the place comes from one source, so look for one small thing in it, not for a change of the add-ons |
| our code | the text changed later. What differs near by in both programs shows the change |
| something else | 1.0 is no witness for this place |

A form is better proven if it gives the code of both programs. What it has decided so far:

| Function | What 1.0 has | What it was |
|---|---|---|
| `t_battlefield::place_castle` 0x562620 | the code of Complete but for one argument | a helper adds the column before the row |
| `t_battlefield::get_impeded_angles` 0x572370 | the code of Complete | `footprint_size` is shifted in place, there is no variable for the half |
| `t_battlefield::initialize_cell_vertex_map` 0x563580 | the code of Complete | the parity is asked of `position.column`, not of `start` |
| `get_class_name` 0x737750, `get_class_description` | the code of Complete | `set_data`, which is copied into both, converts the entry in the assignment |
| `draw_adventure_tile_4_bit_mask` 0x707a90 | the code of Complete | the mask comes before the shift in the four `light_*` functions, as in `alpha_8` |
| `draw_adventure_tile` 0x70a280, exact in Complete with both texts | the code of Complete; ours loaded two registers in another order | the row is halved in both branches, `(32 - column - 1) / 2` and `(column - 32) / 2`, not once behind them |
| `t_combat_creature::append_handler` 0x5f4660 | the code of Complete, instruction for instruction | the closing `return;`: five other places for a second exit give other code in every release |
| `t_battlefield::open_gate`, `check_gate_close` | the calls of Complete | both are exact with a chosen form of `mark_gate`, which is not proven; `mark_gate` was too large to be copied then, too |
| `t_town::read` 0x89bf40 | the same gap in the budget, and a narrower one: 29 to 34 tuples where Complete allows 27 to 46 | exact with a chosen form, which is not proven; what it stands for is older than the add-ons. `window.h` in `town.h` gives both programs the order of the two `size()` |
| `t_dialog_caravan_creation::update_text_and_creators` 0x68f1f0 | without `can_act()` and with 1.0's `get_local_player` every instruction, the offset of `m_locations` left out; it allows up to 47 tuples more, Complete needs 17 to 57 | exact with chosen braces, which are not proven; `get()` at the twelve texts costs 48, fits Complete and is too much for 1.0: one call goes elsewhere |
| `t_dialog_caravan_creation::init_dialog` 0x688220 | with 1.0's inline functions 0.9987: it calls one `get` that ours copies. It refuses the ten variables written `x(f())` that had been chosen | `x = f()` everywhere and `t_bitmap_layer const*`, exact with both compilers. Which two texts use `set_center_horizontal` is chosen: 1.0 needs at least four of them with this text |
| `t_adventure_map::use_replay_shroud` 0x4e2690 | the two buffers as members of the map | the members that the debug build constructs and Complete does not |

**What it does not prove.** Where both programs agree, any text that gives this code will do for both, as with Complete alone. A
form that only fills a gap in the budget stays unproven even if 1.0 has the same gap: for `mark_gate` twelve forms do. What all the
programs together decide stands [at the end](#the-chosen-forms-asked-of-every-program).

## The campaign editor of Complete

`campaign_editor.exe` was linked four days before the game, from the same source and by the same compiler. It cannot say more about a
function that the game has, but it calls some that nobody calls in the game. LINK dropped those from `heroes4.exe`, and the debug map
of October 2002 gives only their size and their calls. The editor is the one program that shows their code.

```sh
homm4 init --editor-exe FILE                       # once in a checkout: campaign_editor.exe, 4,513,792 bytes
homm4 second-target --editor map_renderer          # the pairs of config/retail/editor-pairs.tsv, at most 12 units
homm4 second-target --editor --find map_renderer   # and rows for functions that the table does not have yet
homm4 second-target --editor --order map_renderer  # which of our functions stand in another place there
```

The table has 66 functions of 21 units, and our source gives every byte of them outside of the fields. A pair is only
in it when no other function of ours has the same code, so the short ones and most templates are not.

**What is different in it.** Two flags, and `[inputs.editor-3_0]` in `config/project.toml` names them:

- `/Gr`, as in the old games: a function that is no member takes its first two arguments in ECX and EDX.
- No precompiled header. It shows in the variables of a unit's own: their order in `.bss` is the one that an object without `/Yu`
  has ([what .bss says](README.md#what-bss-says)). In the code it shows only where two 16-bit variables lie side by side, since the
  compiler loads the one whose place is divisible by 4 with 32 bits. `draw_tile_passability` has 883 bytes with the header, 841
  without, and 841 in the editor. Of 8,621 other functions in 54 units four have other code without the header: twice an exit is
  copied and not joined, once two places of the frame are exchanged, once a load stands one instruction earlier.

Whether 1.0 and 1.1 had the header is open: the four functions tried (`get_flag_animation`, `get_alignment_name`, `activate_trigger` and
`draw_adventure_tile`) have the same code with it and without it.

**What it has shown.** `t_obstacle_brush_layer_map` has its name from the editor's type information, which also says that the map is a
member of it and not a base. In `on_terrain_changed_helper` one line and one `else` were wrong, although the debug build agreed with the
old text in the size and in all 80 calls: it does not tell `a - b + c` from `c - b + a`, nor an `else` behind a `return`.
`construct_dib_section` had two bodies that agreed with the debug build in the size and in all calls, and both were wrong. Its caller is a
constructor of `t_dib_section` without masks. The debug map does not have it: nobody used it there, and it is inline.
It is the only one: on 26 December 2026 all functions in the units of the editor were ours, and it had no other function
that sets the table of one of our classes and that we lacked.

### The order of its functions

The editor compiled 102 units of the game itself ([where they stand](../../config/retail/editor-units.tsv)). LINK keeps an inline
function or a member of a template from the first object that has it, and the editor has other units in front. So it shows places
that Complete does not, and with them the order in which a unit read its headers
([the rules](README.md#where-the-bodies-of-a-template-stand)). `--order` compares: 1,854 of our functions are found, and on 25 December
2026 three stood elsewhere with us.

The debug map of 2 October 2002 shows an order too, but of a build that expands nothing and eleven weeks earlier. It puts all inline
functions behind the others, so only two things can be compared:

- **Ordinary functions.** 707 stand in both, with no exception in the same order.
- **Whole class templates.** Of 392 pairs of neighbours 379 have the same order. The other 13 are members like the destructor of
  `t_abstract_cache_data`, whose place follows the first user, and the first user is another one when calls are expanded. Our
  objects have the editor's order in all 13.

So where the map of 2002 proves an order of headers or classes, nothing in the editor speaks against it for Complete. What it settled:

| header or unit | what stands first | who says it |
|---|---|---|
| `abstract_adventure_map.h` | the headers of its members in the order of 2002 | both |
| `adv_object_type` | the constructor of a major subtype, then its `get_subtype_value` | both |
| `bitmap_group_cache.h` | `t_bitmap_group_cache`, then `t_bitmap_group_cache_data` | both |
| `creature_traits` | the table of texts, `vector<t_string_pair>`, then the class of a creature's spells | the editor |

A unit in which nothing stands elsewhere is not proven by it: most headers complete no class template, and then every order gives the
same object.

## All functions against three programs with `/Gr`

The comparison of this section was made with the precompiled header. What was found equal stays equal; of the functions that differed,
`draw_tile_passability` is the one that the header explains.

There is no map editor beside the campaign editor: one program edits both. But 1.0 (March 2002) and the Simplified Chinese 1.1
(July 2002) are the whole game, compiled with `/Gr` like the campaign editor of Complete (December 2002), and all three with
Complete's own compiler. On 25 December 2026 all units were compiled with `/Gr` and every function was searched in the three,
addresses left out. Of 22,016 functions that are exact in Complete (thunks not counted) 16,903 stand byte for byte in at least
one of them: 6,371 in the editor, 10,532 more in the two old games only. 1,775 more differ from the old games in nothing but
offsets of members and constants. Many of them are initializers, short, or from templates. Of the 4,360 ordinary functions of
100 bytes and more, 2,029 stand there byte for byte and 1,137 but for offsets. **What it shows:** other flags mean other
registers, another order and another budget for copies, so a text that is exact only by chance falls here. It found two:
`is_transparent` stood in front of `count` in `draw_adventure_tile` 0x0070a4d0, and in `draw_adventure_tile` 0x0070a280 all
three programs loaded two registers in another order than ours, until the row was halved in each of the two branches. A function
that is open in Complete and differs in the same place here has a fault in its text, as `get_class_name` 0x00737750 had. If only one program differs, it is the state of
the compiler as a rule: in about twenty functions 1.1 has another order of a few loads or other registers where 1.0 has our
code. **What it cannot show:** 1,816 functions have other code in the old games and 759 have none that we could find, since the
text changed up to Complete (`t_default_hero_list::get_generic` 0x00667f10: in 1.0, at 0x00633700, the heroes have no names of
models yet, and the editor does not have the function); 733 are too short to be searched. For these Complete stays the only
witness of the machine code. And texts that are the same for the compiler under both flags stay the same here: names, braces,
`i++` or `++i` are not proven.

30 functions have the same instructions as ours in another order, in other registers or with another frame. The frame is
larger as a rule because a class has grown. The others are the places to look for a text that is exact by chance. Those
that differ in both old games are worked through below. `t_map_renderer::t_impl::dirty` 0x0077ed10 (registers) is not
among them. What changed in the game itself between the programs stands in
[a page for players](../versions/first-release-to-complete.md).

### Only registers or the order are different

Thirteen functions that are exact in Complete had the same other registers, or the same other order, in both old games. That looked
like a text that is right only by chance. It was not: all thirteen texts are right. In eleven the developers changed something
after July 2002, and with the old form our text gives both old games:

| Function | What the old games have |
|---|---|
| constructor of `t_adventure_event_base` 0x499980 | a handler where Complete has the pointer to the playback |
| `t_army_mover::end_move` 0x5469d0, `do_movement` 0x545560 | `m_window` as a plain pointer |
| `t_adventure_map_window::move_enemy_army` 0x4f8740 | `m_attacking_army = army;` as the first statement |
| `t_window::run_modal` 0x720c80 | `m_modal_result = 0;` in front of the loop |
| `t_town_window::caravan_handle_arrivals` 0x8bc800 | other parameters of the constructor and of `init_dialog` |
| `t_beastmaster_hut::activate_trigger` 0x58ae80 | other parameters of `learn_skill`, `update_class` and `ok_dialog` |
| `t_new_map_options_dialog::begin` 0x7c1410 | `t_player_setup` without `network_id` |
| `get_combat_actor_model` 0x5d8440 | 67 creatures, not 74, and another state of the compiler |
| `t_area_spell::place_spell` 0x717e70, `t_battlefield::launch_missile` 0x56a190 | `k_combat_actor_action_walk` is 13, not 10 |

One thing is open: in `activate_trigger` 1.1 calls `size()` twice in the other order than 1.0 and ours. That is in the library's
`vector::operator=`, not in a text of ours, and up to 63 declarations in front do not turn it. The constructor of `t_skill_choice_dialog`
0x84e780 has the same place: 1.1 and the Chinese edition ask for the other order there, 1.0 and Complete for ours. In front of it up to
40,000 declarations turn nothing in the first two.

The other two, `get_flag_animation` 0x44aa80 and `get_alignment_name` 0x8a8e70, are a tie between two places of the frame that only
`/Gr` needs. The number of declarations in front of the function decides it: 32 of 64 numbers give the order of the old games for the
first, 28 for the second. Complete's code is the same with all 64.

The campaign editor has both functions and settles them, since it has `/Gr` too and was made from Complete's own source. Our
`get_flag_animation` is equal there as it stands; the old games ask for 22 to 53 declarations more in front, the editor for 0 to 21 or
54 to 63. So the text is right, and the headers in front of it changed.

`get_town_type_name` 0x647570 and `get_alignment_name` 0x6479c0 have the same text and differ in the two places of the frame. The
strings tell them apart: the first one reads "Haven.town". With 20 to 45 names more in front both are the editor's, and the old games
ask for 13 to 40 in front of `get_alignment_name`. So `town_properties` lacks 20 to 40 names of the original's, and it did in all
versions: four editors, linked in April, June, September and December 2002, have the same two frames. What is missing has no static objects, since the
numbers 14 and 16 of the guards are those of October 2002 and fit their places in `.bss`. Of the headers that `skill_properties` and
`artifact_properties` read beside the same ones, `string_pair.h` or `pointer_cache.h` alone would do, but so would `<algorithm>`, `<bitset>`
and about a third of all headers. Nothing in the unit uses one of them, so none is in the source. `<map>` and `<vector>` in the common header do it
for both functions and leave every other function of both programs as it is, so they stand there as a [flagged lever](../cleanup/levers.md)
([the calculation](../vc6/counters.md#which-headers-could-be-missing)).

`set_requirements` 0x853f00 and `set_properties` 0x853850 have our code in Complete, in 1.0, in 1.1 and in the editor. Only the Chinese
edition asks for more names in front, 7, 8 or 32, and it takes the same number for both. One form gives 7: `external_string.h` with
`load_all`, `t_list` and `get_list` of the debug build declared in the release too. It is not in the source. No other unit speaks
for it, and `t_adventure_frame::dig` 0x4ac160, which turns with every such number, is not exact with it now.

So look in this order:

1. **Does `/Gr` change our own code of the function?** If not, one text cannot give both codes, and the source was another one.
2. **The debug build of October 2002.** Its calls and the notes of the reading table (`config/inlines/read`) named seven of the
   eleven changes already. Put the old form into the text or the header for a trial and compare with the old game.
3. **The numbers.** The comparison leaves out constants and offsets, so read the two listings themselves. A constant can change
   registers far away from it: 10 for `walk` is also the number of the exception state at the end of `place_spell`. The
   compiler keeps a number that comes twice as a value, one value more in a block raises the priority of the others there, and so
   two registers change places.
4. **The state.** 1 to 63 unused `extern int` in front of the function, all of them: steps of 8 miss a narrow window.

## The chosen forms, asked of every program

Where several forms gave Complete's bytes, one was chosen, and a comment at the function says so. Each program has its own compiler,
its own flags or an older state of the other functions, so each has another budget at the same place. On 26 December 2026 the known
forms of these places were compiled for eight programs: Complete, the Chinese edition, the English and the Traditional Chinese 2.2,
1.1, 1.0, the campaign editor and the debug build. The Polish edition (Service Pack 4) has Complete's own code at every one of them, so
it adds nothing.

The Traditional Chinese 2.2 has the text of the English 2.2 and the compiler of the Chinese 3.0, both with the game's flags. In the 26
units with these places 2,961 functions are equal in Complete, the Chinese edition and the English 2.2, and all of them are equal there
as well, so its answers count. It refutes no chosen form, and it takes and refuses each other form as the Chinese edition does: where
a table below names that one, both refuse. Only `t_new_map_dialog::create_controls` and `menu_click` have an older text there and
decide nothing.

The 1.x of January 2003 was not asked. It needs the C2 of the Processor Pack (build 9044) and `/Gr`; Complete's compiler gives only 1,123
of the 2,210 functions there that Complete and 2.2 share, where 1.1 has 2,103 of 2,619.

**Another form than the chosen one is right:**

| Function | The form | What decides |
|---|---|---|
| `t_progress_bar` constructor 0x7e8170 | the local for the four edges is a `t_window*`, not a `t_bitmap_layer_window*` | with it alone the text is equal to the debug build and exact in all releases; the conversions are the 12 tuples that were missing |
| `record_animating_object_ids_in_rect` 0x782cf0 | one `||` at the head, another name for the point of the second loop, parentheses at the first | the debug build wants the `||` and the name, six releases 3 to 6 tuples more. Which of four variables has the parentheses is chosen |
| `t_map_renderer::tile_hit_test` 0x786340 | one more `+=` in the loop, whose result nobody reads | the debug build has nine bytes for it. The old answer, the last line in both arms, fits only the debug build |
| `t_saved_game_header`, the number of the expansion | its type is that of the parameter of `t_adventure_map::initialize` and not `int` | `put<int>` makes a copy of it, and without a conversion in the call `t_adventure_map::read` 0x4d44a0 is exact in the Chinese edition, too |

**The chosen form is the only one that all programs take:**

| Function | The form | What refuses the others |
|---|---|---|
| `t_attack::resolve` 0x553440 | names for the ids of both creatures in front of four rolls | both editions of 3.0 and of 2.2, if one of the four stands in its call |
| `t_combat_results_listener::apply_results` 0x610780 | the local `is_over` | both editions of 3.0 and of 2.2, for eight spellings with the call in the condition |
| `t_combat_creature::append_handler` 0x5f4660 | the closing `return;` | all five releases, for five other forms |
| `t_summon_obstacle::execute` 0x87a770 | `!total` | Complete and 2.2; the debug build takes `total == 0`, too |
| `t_adventure_enemy_marker::mark_enemies` 0x498460 | parentheses at both iterators | the Chinese edition |
| `t_adventure_map::remove_by_deletion_marker` 0x4df4b0 | the list is `const` | the Chinese edition |
| `t_adventure_map::remove_visibility` 0x4e0a60 | `tile` is a `t_abstract_tile` | the Chinese edition, and all for a `t_adventure_tile` |
| `t_new_map_dialog::create_controls` 0x7b3ce0 | `m_background` and `m_grid` are `t_window` | both editions of 3.0 |
| `t_adventure_frame::replay_turn_finish` 0x4bb8e0 | the last test has no `!= 0` | both editions of 3.0 and 2.2, in `new_campaign`, which copies it |
| `t_adventure_frame::menu_click` 0x4bd620 | the local `is_network` | both editions of 3.0, for the call in the condition |
| `t_adventure_tile::is_blocked` 0x47dca0 | the `else` | its place in all six games: without the `else`, or with braces or `== false` instead, `get_point_indices` copies it, and it stands elsewhere |

**Several forms fit every program that has the function.** The comments name them, so nobody has to ask again: `mark_gate`,
`give_hero_gem_bonus`, `do_apply_lighting`, `t_town::read`, `update_text_and_creators`, `t_dialog_caravan_creation::init_dialog`,
`t_player::read`, `create_artifacts` of the creature banks, `assign_global_id`, `record_placement_event`, `should_retreat`,
`t_battlefield::initialize`, `choose_skill`, `buy_clicked` of the seminary, `display_skill`, `create_spell_icons`,
`t_vector_set::insert`, `compute_tile_point_margin_type`, the carry-over of a campaign 0x5aa960,
the options of a new map 0x7c1e20, `t_game::initialize` in heroes4.cpp, the place of `i` and `j` in `evaluate_victory_condition`, and the
four edges of the border (`draw_bottom_edge` and its neighbours).

**No release has the function**, not even one of the editors, so only the size in the debug build speaks: `t_hero::ai_start_turn`,
`calculate_mage_guild_level`, `build_distance_points`, `ai_value_of_additional_hit_points`, `is_ownable`, `contains_water`,
`validate_water_step`, `t_palette_creator::find`, `t_main_menu::click`, `t_bink_wrapper::draw_to`, `check_iso_cell`,
`check_iso_cell_alpha`, `initialize_passability_map` and `t_simple_adv_object_image_24::set_frames`.

What helped:

- **Ask for the place, too.** A form that changes no code can still move a function in the object, as in `is_blocked`. Leave out the
  thunks: their order follows addresses in the compiler's memory, and forms that have nothing to do with it change it.
- **Functions that one caller copies share its budget.** `assign_global_id` and `record_placement_event` both stand in `place_object`:
  braces in the one pay for the missing `else` of the other. So try a refused form again with the others a little dearer.
- **Begin with the text that is equal to the debug build** and ask how many tuples the releases want on top
  (`homm4 vc6 predict-inline`). Then look for a type or a conversion. The progress bar and both functions of the map renderer were
  found so: their chosen forms had moved away from the debug build to win those tuples.
- **A variable of the base class is a cause worth trying first.** `t_window* window = new t_bitmap_layer_window(...)` costs 2 to 3 tuples for
  each assignment and leaves no trace, and it was right in the progress bar and in the dialog of a new map. It explains `t_game::initialize`, too.
- **Braces round single statements are not the common cause.** With them at every `if` of ten units 28 of 660 functions lose a call.
