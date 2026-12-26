<!-- Written by `homm4 sema open --write-readme`; do not edit. -->
# Forms of 2002

The debug build of 28 October 2002 survives as a linker map: the size of each function and the places of its calls. A function of ours that differs there has a form that the developers did not write, or Complete changed it. This page is the memory of that work: what is left, and what was compiled already with which result, so that nobody compiles the same form again. [How to read the map and which forms worked](../matching/README.md#forms-of-2002).

The notes come from the ledger, `config/inlines/read/FILE.tsv`. Write one with `homm4 sema inlines --read --again --note 'tried DATE: the forms, with what each gave; untried: the next idea' FUNCTION`, and this page again with the command above. `homm4 sema open UNIT` shows one unit with its objects as they are.

| Functions that 2002 has too | |
| --- | ---: |
| equal to 2002: the size and every call | 10,379 |
| changed by Complete, or in the branch of 2002 alone: compiled so it was equal, or the difference is accounted for | 1,195 |
| open: looked at, with an idea that nobody compiled | 18 |
| open: never looked at | 0 |
| open: tried out, no idea left | 65 |
| of those that Complete changed, 1.1 of July 2002 has the code to the byte: [doubt](#doubt-called-a-change-of-complete-but-11-has-the-code) | 14 |
| of all these, with other parameters or another result in 2002: 80 equal, 260 changed by Complete, 7 open (0 never looked at) | 347 |
| made by the compiler for a class that differs, [no reason written](#made-by-the-compiler) | 4 |
| initializers of variables that differ, most often tables with other entries; not looked at one by one | 3 |
| of 2002, not in our source, and not explained | 6 |

All debug objects were made from the sources as they are.

"Unchanged in" names the older programs that have the code of our text. The source of the debug build is that of the 1.x versions. So a function that stands in 1.0 of March or in 1.1 of July 2002 has not changed, and its difference is ours to find. If only 2.2 of October 2002 has it, the add-on can have changed it. "offsets": the same instructions, but a class has grown. "perhaps": the same code, but so short that it can be another function. "no address": Complete has no code of its own for it.

A clue is a length that had one cause wherever somebody found it; `homm4 sema open --clue NAME` lists its functions:

| Clue | What to try first | Open functions |
| --- | --- | ---: |
| param | 10 bytes more, or 6 with a short jump, in a condition: one more `&& param != 0`. The release drops it where the function has returned for it | 9 |
| nesting | 1 byte at the first condition that differs. Fewer: the body stands inside the condition (`je` over it, 6 bytes). More: the test ends in return or continue (`jne` and `jmp`, 7 bytes) | 0 |
| local | 3 bytes in front of the first call: one local more or fewer, often one variable for two loops | 5 |
| rows | 7 bytes more where a loop begins: `offset.column = 0;` in front of `for (offset.column = 0; ...)` | 0 |
| constant | 7 bytes more elsewhere: `int const k_x = N;` in the function | 9 |
| players | two calls more of 7 bytes at get_player(i): `*m_map->get_players()[i]` | 0 |
| assertion | one call more and 26 to 33 bytes: an assertion. 26 or 29 for a local or `false`, 28 or 31 for the first member of a parameter, 29 or 32 for another member; the higher number is a line above 127 | 2 |
| listener | the base t_adventure_frame_listener, only in Complete, and something else besides | 1 |

| Unit | Equal | Changed by Complete | Open | Ideas | Never | Tried |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [adventure_ai](#adventure_ai) | 137 | 26 | 3 | 0 | 0 | 3 |
| [adventure_frame](#adventure_frame) | 78 | 61 | 3 | 3 | 0 | 0 |
| [adventure_path_finder](#adventure_path_finder) | 31 | 0 | 3 | 0 | 0 | 3 |
| [combat_window](#combat_window) | 42 | 36 | 3 | 1 | 0 | 2 |
| [town_window](#town_window) | 70 | 30 | 3 | 1 | 0 | 2 |
| [adventure_map](#adventure_map) | 259 | 51 | 2 | 0 | 0 | 2 |
| [army](#army) | 95 | 11 | 2 | 0 | 0 | 2 |
| [artifact_properties](#artifact_properties) | 11 | 1 | 2 | 0 | 0 | 2 |
| [bink_wrapper](#bink_wrapper) | 17 | 0 | 2 | 1 | 0 | 1 |
| [fireball](#fireball) | 54 | 3 | 2 | 0 | 0 | 2 |
| [map_renderer](#map_renderer) | 205 | 12 | 2 | 0 | 0 | 2 |
| [player](#player) | 81 | 25 | 2 | 0 | 0 | 2 |
| [sound](#sound) | 39 | 4 | 2 | 0 | 0 | 2 |
| [spellbook_window](#spellbook_window) | 48 | 3 | 2 | 0 | 0 | 2 |
| [town_prison_window](#town_prison_window) | 4 | 2 | 2 | 1 | 0 | 1 |
| [windows_game](#windows_game) | 62 | 4 | 2 | 0 | 0 | 2 |
| [adv_altar](#adv_altar) | 10 | 1 | 1 | 0 | 0 | 1 |
| [adv_blacksmith](#adv_blacksmith) | 1 | 2 | 1 | 0 | 0 | 1 |
| [adv_object_model](#adv_object_model) | 43 | 0 | 1 | 0 | 0 | 1 |
| [adventure_enemy_marker](#adventure_enemy_marker) | 14 | 2 | 1 | 0 | 0 | 1 |
| [adventure_events_mover](#adventure_events_mover) | 9 | 0 | 1 | 0 | 0 | 1 |
| [adventure_events_set_owner](#adventure_events_set_owner) | 7 | 0 | 1 | 0 | 0 | 1 |
| [adventure_sounds](#adventure_sounds) | 16 | 0 | 1 | 1 | 0 | 0 |
| [army_dialog_garrison](#army_dialog_garrison) | 1 | 1 | 1 | 0 | 0 | 1 |
| [army_mover](#army_mover) | 21 | 12 | 1 | 0 | 0 | 1 |
| [attackable_obstacle](#attackable_obstacle) | 13 | 0 | 1 | 0 | 0 | 1 |
| [basic_dialog](#basic_dialog) | 49 | 2 | 1 | 0 | 0 | 1 |
| [battlefield](#battlefield) | 205 | 67 | 1 | 1 | 0 | 0 |
| [bitmap_group_window](#bitmap_group_window) | 9 | 0 | 1 | 0 | 0 | 1 |
| [combat_path_finder](#combat_path_finder) | 6 | 1 | 1 | 0 | 0 | 1 |
| [combat_spell_single_target](#combat_spell_single_target) | 221 | 3 | 1 | 0 | 0 | 1 |
| [creature_bank](#creature_bank) | 19 | 3 | 1 | 0 | 0 | 1 |
| [creature_info_window](#creature_info_window) | 14 | 1 | 1 | 1 | 0 | 0 |
| [default_artifacts](#default_artifacts) | 80 | 1 | 1 | 0 | 0 | 1 |
| [dialog_file](#dialog_file) | 14 | 4 | 1 | 1 | 0 | 0 |
| [dialog_garrison](#dialog_garrison) | 9 | 4 | 1 | 0 | 0 | 1 |
| [dialog_teleporter_entrance](#dialog_teleporter_entrance) | 14 | 3 | 1 | 0 | 0 | 1 |
| [draw_terrain](#draw_terrain) | 20 | 0 | 1 | 1 | 0 | 0 |
| [estimate_outcome](#estimate_outcome) | 1 | 1 | 1 | 0 | 0 | 1 |
| [font](#font) | 16 | 1 | 1 | 0 | 0 | 1 |
| [game_application](#game_application) | 12 | 2 | 1 | 0 | 0 | 1 |
| [game_window](#game_window) | 127 | 1 | 1 | 1 | 0 | 0 |
| [gateway_base](#gateway_base) | 10 | 0 | 1 | 0 | 0 | 1 |
| [get_artifact_damage_modifier](#get_artifact_damage_modifier) | 72 | 0 | 1 | 0 | 0 | 1 |
| [linkage_data](#linkage_data) | 5 | 0 | 1 | 0 | 0 | 1 |
| [mage_guild_window](#mage_guild_window) | 19 | 2 | 1 | 1 | 0 | 0 |
| [main_menu](#main_menu) | 28 | 29 | 1 | 0 | 0 | 1 |
| [memory_buffer](#memory_buffer) | 25 | 0 | 1 | 0 | 0 | 1 |
| [metatile_map](#metatile_map) | 34 | 0 | 1 | 0 | 0 | 1 |
| [ownable_garrisonable_adv_object](#ownable_garrisonable_adv_object) | 448 | 9 | 1 | 0 | 0 | 1 |
| [quest_site](#quest_site) | 45 | 8 | 1 | 0 | 0 | 1 |
| [random_town](#random_town) | 3 | 0 | 1 | 1 | 0 | 0 |
| [sanctuary](#sanctuary) | 23 | 4 | 1 | 0 | 0 | 1 |
| [scale_bitmap](#scale_bitmap) | 5 | 0 | 1 | 1 | 0 | 0 |
| [simple_dialog](#simple_dialog) | 2 | 4 | 1 | 0 | 0 | 1 |
| [simulated_combat](#simulated_combat) | 58 | 6 | 1 | 0 | 0 | 1 |
| [sorted_clip_list](#sorted_clip_list) | 27 | 2 | 1 | 1 | 0 | 0 |
| [split_creatures_dialog](#split_creatures_dialog) | 3 | 1 | 1 | 0 | 0 | 1 |
| [stationary_combat_object](#stationary_combat_object) | 29 | 7 | 1 | 1 | 0 | 0 |
| [summon_obstacle](#summon_obstacle) | 13 | 1 | 1 | 0 | 0 | 1 |
| [town_list_window](#town_list_window) | 18 | 0 | 1 | 0 | 0 | 1 |
| [turn_duration_timer](#turn_duration_timer) | 0 | 1 | 1 | 0 | 0 | 1 |

## Functions that we lack

- `bitset<188>::operator[](unsigned int) const` in adv_shrine: every function of the file has the size and the calls of 2002, so the map does not tell which place needed it
- `t_counted_ptr<t_caravan>::get() const` in adventure_ai: one of the places that hand a caravan on as a pointer says get(), the others leave the conversion to the compiler; the same code and the same length, so the map does not tell which
- `t_random_number_generator::t_random_number_generator(long)` in adventure_map: the place that had it is not known
- `t_artifact_set::t_artifact_set(bitset<232> const &)` in adventure_map: the place that had it is not known
- `t_abstract_function_1<void, t_adventure_event_base *>::t_abstract_function_1<void, t_adventure_event_base *>()` in adventure_map: the place that had it is not known
- `t_counted_const_ptr<t_combat_creature>::operator*() const` in combat_creature: the variable or member of this type is not known

## adventure_ai

- **tried** `t_adventure_ai::do_turn(t_adventure_frame *)`<br>adventure_ai.cpp; 0x5f4 bytes, there 0x5fd; 62 calls, there 61; frame, ?, registers; unchanged in: -<br>read 2026-12-26, looking for a named constant: our sources have no constant that is false and asked in an if, the map of 2002 lists no static data (only functions), and the program of July 2002 calls start_turn directly behind the flush, as Complete does, so the constant was false there too. The count of register loads adds one condition: at the text of the second log 2002 is one load behind ours, so its first block loads 4, 7 or 1 registers where our four calls and the test load 5. The 13 bytes in front of the first and the fifth call fit, besides the forms of the comment, a test of the constant and a bool stored in a global (7) with a plain function, which nobody has compiled; untried: none that the sizes can decide
- **tried** `t_ai_army_builder::merge_with_existing_data(const t_creature_stack &)`<br>adventure_ai.cpp; 0x1f5 bytes, there 0x204; 22 calls; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: the search over single changes and their joins, three rounds, 281 forms: only constants in front of the first call come near (two pointers = 0 leave 1 byte). The 15 bytes stand in front of the first call, change no other distance and are no assertion: numbers that nothing reads. An int = 0 and two bools = false fit, so does a copy of a member with a copy of the parameter, and others; all old releases have our code. Which it was cannot be told; untried: none
- **tried** `t_adventure_ai::calculate_value_of_location(const t_adv_map_point &)`<br>adventure_ai.cpp; 0x21c bytes, there 0x213; 15 calls; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>read 2026-12-26: one question of the note is answered. The program of January 2003, the release of the branch of the debug build, has this function at 0x475b60 to 0x475d69 with the end of Complete: the cost is loaded and its upper half stored in front of the multiplication by k_value_scale. So the branch of 2002 had no text of its own: one text gives 9 bytes less without optimization and this order with it, unless the compiler of that program (the one with the processor pack) orders otherwise. The count of register loads has no witness, the 9 bytes lie behind the last call among instructions of the floating point unit. Measured here: the single return is 97.95 in Complete, the multiplication stands in front of the load, as in the first return of the same function, which is one expression and has that order in Complete too; untried: none

## adventure_frame

- **ideas** `t_adventure_frame::set_resolution(int)`<br>adventure_frame.cpp; 0x26f7 bytes, there 0x254d; 402 calls, there 369; frame, class, ?, registers, signature; unchanged in: -<br>tried 2026-12-25: not compiled in the form of 2002: read by order of the calls only. The scroll window for the day, the timer, the handler of the army window and the last loop over the windows are of Complete; 2002 fetches the bitmaps with two calls instead of three for each of the three sizes and copies the icons in a loop of its own at the beginning. untried: the function without the four parts of Complete, then the bitmaps through a bitmap cache of one call
- **ideas** `t_adventure_frame::t_adventure_frame(t_adventure_map *, t_window *)`<br>adventure_frame.cpp; 0x7dd bytes, there 0x651; 94 calls, there 74; other parameters in 2002; frame, ?, registers; clue: local; unchanged in: 2.2<br>read 2026-12-26 by the distances of the body, nothing compiled: the three places of the trial of 25 December say more. (1) Behind the assignment of the hourglass 2002 has 13 bytes and a call, then move_memory_window_to_front at 5: one store of 10 bytes (one of m_updates_held and m_update_needed, not both) and a function of the frame itself without arguments, or a number stored in a member beyond 0x80 and a plain function. (2) In front of m_path_finder = 0 are 36 bytes of stores for our 20: three pointers or numbers taken from parameters (12 each), or two numbers and one bool (13 + 13 + 10). (3) The 13 bytes behind the animated cursor stand between two places that are 12 and 9 shorter by the frame, so what is new there is 13 plus a multiple of 3: its window is kept, in a local or a plain pointer; untried: the session of the third parameter kept in a plain pointer among the three stores of (2), and the animated window kept in a local
- **ideas** `t_adventure_frame::replay_turn()`<br>adventure_frame.cpp; 0x316 bytes, there 0x26b; 33 calls, there 29; ?, registers, frame, signature; unchanged in: 2.2<br>tried 2026-12-26: compiled without the test of can_act, with select_town(0) of one argument, and with a function without arguments of m_map behind attach_replay_adventure_map(): the first 18 calls of 2002 at their distances (the 7 bytes at the head are the flag of the temporary text, no local). Left: the 10 calls behind it, 0x16 0x11 0xa 0x1c 0x28 0x23 0x19 7 0xc 0xf and the end at 0x15. The jump of the test of m_replay_map is short, so they stand outside its block, or the block is the failure and ends with a return (then 0x16 is its jump of 5 and 12 bytes in front of the next call); the last two are destructors of two locals that live to the end; 0xa fits operator new for an object of 128 bytes or more; untried: t_adventure_event_playback of 2002 (list of events, attach, set_player_turn, start, none of them virtual) as these calls

## adventure_path_finder

- **tried** `find_enemy(t_adventure_map &, const t_adventure_enemy_marker &, t_adv_map_point, const t_creature_array &, t_direction *)`<br>adventure_path_finder.cpp; 0x216 bytes, there 0x26a; 14 calls, there 20; ?, frame, registers; clue: constant, param; unchanged in: -<br>tried 2026-12-25: compiled with get_direction_offset() and assert(army.X() == marker.get_army()->X()), X an unnamed member function without arguments: the assert, the ramp, the step and the four calls at the end are equal, the && from there. Left: 10 bytes of the prologue (more locals), 4 before is_ramp_open, 36 after the step, where 2002 does not ask for the data again, and three calls (15 35 22) between the first and the last iterator; untried: none
- **tried** `t_adventure_path_finder::check_water(t_path_step &)`<br>adventure_path_finder.cpp; 0x467 bytes, there 0x468; 21 calls, there 22; ?, registers; unchanged in: -<br>read 2026-12-26 with the count of register loads: no place of 1 byte, so the count is the same as ours or has no witness. Two facts. (1) The two places are one: 19 bytes in front of each virtual call. The 4 more of the second (23) are its jump over the block of is_boat, which is long in 2002 because the block grew past 127 bytes, and short here. (2) The program of January 2003, of the branch of the debug build, has the code of Complete at 0x4ea560: the trigger is stored in the step, loaded from there once, and is_actor is called through it, and it calls get_direction_offset() for each direction. So the 19 bytes leave nothing in a release of the same branch. Counted: all four mentions of the trigger through step.trigger with its test give 27 more, the answer kept as a pointer to the virtual base 16 (3 short); the 2 bytes less behind the first call are a jump of an else that 2002 does not have; untried: none
- **tried** `t_adventure_path_finder::search_to(const t_adv_map_point *, unsigned int, t_handler_2<const t_adventure_path_point &, bool &>)`<br>adventure_path_finder.cpp; 0xdd4 bytes, there 0xdc7; 78 calls; frame, ?, registers; unchanged in: -<br>tried 2026-12-26: 18 of the 21 places settled, in the source, exact with both compilers. (1) The frame: simple_search and destination_data lie within 0x80 in 2002, too_far, computer_search and is_owned_by_computer beyond; the four names are ours and put them there (13 places of 3 bytes). (2) step.to = t_adventure_path_point(points[step.direction]); with the point named: the answer of the constructor is pushed (1 byte for 7), and that one register load less was the whole of the five places of 1 and 2 bytes around check_water, get_terrain, the assertion and push. Left: the two assertions behind the test for a shorter way, whose words are a guess: their tests have 12 and 8 bytes in 2002 for our 15 and 17 (12 fits a bool of the frame beyond 0x80, such as the two that nothing else reads, or a member of data against a small number; 8 fits two locals within 0x80 or the first member behind a near pointer against a small number); and 1 byte less in front of the virtual call of the trigger, where no instruction depends on the register; untried: none for the byte

## combat_window

- **tried** `get_alternate_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: 1.0, 2.2<br>read 2026-12-26 for the count of register loads: it has no witness here. Behind the 20 bytes no instruction changes its length with the register (the loop has only imm8 and offsets of the frame, the table is addressed with 6 bytes by any register), so the count can neither refute nor confirm a form; the frame has 10 dwords or more either way. An array = { 0 } in place of memset has 19 bytes and no call, so it is out; untried: none that the sizes can decide
- **tried** `get_preferred_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: - (no address in Complete)<br>read 2026-12-26 for the count of register loads: it has no witness here. Behind the 20 bytes no instruction changes its length with the register (the loop has only imm8 and offsets of the frame, the table is addressed with 6 bytes by any register), so the count can neither refute nor confirm a form; the frame has 10 dwords or more either way. An array = { 0 } in place of memset has 19 bytes and no call, so it is out; untried: none that the sizes can decide
- **ideas** `get_terrain_weights(const t_adventure_map &, int *, const t_level_map_point_2d &, const t_map_point_2d &)`<br>combat_window.cpp; 0x23c bytes, there 0x26c; 21 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>read 2026-12-26 for the count of register loads: no witness, the function has no global and no constant above 127 behind the three places. Measured again: 5 in front of memset (a size that is a local or parameter times a number: mov, shl or imul, push), 33 between the constructor of rect and &lt;&lt;=, 10 between += and the first >>; both larger places hold no call, so they are stores that are dead in the release, and many sums of 14 (a point copied from a reference), 12 (a point copied), 9 (a member plus a number), 7 fit; untried: a first value of area.bottom_right (row + 1, column + 1: 23 bytes)

## town_window

- **tried** `t_town_window::creature_double_click(t_creature_array_window *, int)`<br>town_window.cpp; 0x12c bytes, there 0x17a; 10 calls, there 15; ?; unchanged in: 2.2<br>read 2026-12-26 for the count of register loads: it agrees with the note. The two copies of the new dialog take eax and ecx, so an argument loaded for run_modal comes in edx (a global bool: 7 bytes, 5 more, not the 4), and behind run_modal every register is a forced ecx, so nothing later can tell. The frame of 2002 has the 6 dwords of ours (the first call at 0x3f in both), so no local came in; a small number and a loaded local or parameter as two arguments (2 + 4 for our 2) keep the 4 bytes; untried: none
- **tried** `t_town_window::trigger_temporary_army_events()`<br>town_window.cpp; 0x15a bytes, there 0x164; 19 calls; ?; clue: param; unchanged in: offsets in 1.0, 2.2<br>tried 2026-12-26: seven forms with the long continue (the increment of the loop lies more than 127 bytes in front, so a continue here has 5 bytes, not 2): if (i->second.get() != 0) { if (i->second->empty()) continue; i->second->trigger_events(); } has 5 of the 10 bytes and every other distance; a second continue behind the call or in an else lands behind the call, a test of a constant in between is 6 too long, && true 1 short. The count of register loads has no witness: behind empty() every register is the forced ecx of a call. So 5 bytes without a call and without a place in the frame are still missing behind the continue; a bool of the window beyond 0x80 set there (10) would stay in the release; untried: none
- **ideas** `t_town_window::build_all()`<br>town_window.cpp; 0x27e bytes, there 0x20c; 33 calls, there 27; ?; unchanged in: 2.2<br>read 2026-12-26: the count of register loads has no witness behind update_nobility_display(): no instruction there changes its length with the register. Two facts more. (1) The program of July 2002 (build_all ends at 0x82702f) has the text of Complete: the loop with break and fade_in, both window updates, and nothing behind update_nobility_display. So the text of 2002 (while loop without fade_in, one window update, two calls more) is no older state of the release source but a text of the debug build alone, most likely a second body under #ifdef _DEBUG, which would stand in Complete too and leave nothing. (2) The frame of 2002 has the 7 dwords of the trial and no esi (the first call stands at 0x3c with both), so the 5 bytes behind the second call are code: a long jump, a comparison of the answer with a small number and a short jump, or the answer stored in a global (mov [x], eax or al: 5 bytes), which no reading had so far; untried: which two functions; a block under #ifdef _DEBUG can go into the source only with them

## adventure_map

- **tried** `t_adventure_map::choose_next_month_creature()`<br>adventure_map.cpp; 0x8af bytes, there 0x8c0; 99 calls, there 97; frame, ?; unchanged in: -<br>since 26 December exact without the flagged adventure_event_functions.h: with the constructor of t_caravan_set from its base it is exact with all numbers of names in front that were tried (31 of 64, Service Pack 5). Without that constructor and the include: with none of 0, 1, 46 to 51. With both: with none of 0 to 4 and 58 to 63
- **tried** `t_adventure_map::get_percent_explored(int) const`<br>adventure_map.cpp; 0x101 bytes, there 0x104; 8 calls; frame; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: explored_count * 1.0f / tile_count and one local of 4 bytes that nothing reads: equal to 2002, and exact in 1.1 and Complete; what the local is called is not known; untried: none

## army

- **tried** `t_army::execute_script(t_army_scriptable_event, t_army *)`<br>army.cpp; 0x39e bytes, there 0x3b0; 43 calls; frame, signature; clue: param; unchanged in: -<br>tried 2026-12-26: the +12 is the virtual execute of 2002 (its __chkesp stands there, so all 43 calls agree) and Complete has changed it. The +6 is the frame alone: 28 to 36 bytes more above this, or 40 below it, that no code of 2002 touches; the context and all of its constructors have the size of ours. Contexts, pointers and unused locals are compiled; an unused array of 32 characters would fit as well as others, so what it was cannot be told
- **tried** `t_army::trigger_event(t_army &)`<br>army.cpp; 0xf4 bytes, there 0xf7; 9 calls; constant; clue: local; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all that differs is one local of 4 bytes with a constant (7 bytes) in front of the first test, nothing reads it: int const k = 1 and t_player* owner = 0 are both equal and exact. The place is the same for each name, so what it was cannot be told

## artifact_properties

- **tried** `get_potion_effect(t_artifact_type)`<br>artifact_properties.cpp; 0x22c bytes, there 0x240; 3 calls; ?; unchanged in: 2.2<br>tried 25 December by the search tool: 23 bytes more in 2002; two changes together fill them and are exact in Complete: the test of s_effects_ready in a bool that is compared with true, or the number of the potions in an int first and the result in a local. None is proven, so none is put in; one potion more in the table (+20) fits, too
- **tried** `get_icon(t_artifact_type)`<br>artifact_properties.cpp; 0x33a bytes, there 0x340; 34 calls; signature; clue: param; unchanged in: 2.2<br>tried 2026-12-26: 86 compiled changes: is_cut(type) kept in a bool leaves 1 byte, && type != k_artifact_none is equal; which second question 2002 asks is not known

## bink_wrapper

- **tried** `t_bink_wrapper::open_bink_stream(bool, int, bool, int)`<br>bink_wrapper.cpp; 0x37b bytes, there 0x382; 35 calls; ?; clue: constant; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: one local of 4 bytes with a constant behind next_frame(), which nothing reads, is equal to 2002 and exact in 1.1 and Complete; its name is not known. m_is_new_frame = true there is exact, too, but one byte longer than 2002, since the next load takes another register; every other member with true or false, in front of the call and behind it, is not exact; untried: none
- **ideas** `t_bink_wrapper::write(std::streambuf &) const`<br>bink_wrapper.cpp; 0x10e bytes, there 0x257; 11 calls, there 13; ?; clue: constant; unchanged in: - (no address in Complete)<br>tried 2026-12-26: read by the lengths, nothing compiled: the calls at 90 and 96 are c_str() and fopen(c_str(), "rb") (6 bytes apart), those at e3 and f2 fseek(file, 0, SEEK_END) and ftell(file), and file lies beyond 0x80 (15 bytes from one to the other, 12 if near), so a buffer lies on the stack. The call at c2 has 14 bytes of arguments, as a function that gets the stream and m_resource_name. Not known: the first call with 45 bytes in front of it and 52 behind, and what stands from 133 on; untried: a head with memset or a put of a version, and a loop with fread and sputn over the buffer

## fireball

- **tried** `-::t_fireball_releaser::compute_origin(const t_map_point_3d &, const t_map_point_3d &) const`<br>fireball.cpp; 0x155 bytes, there 0x15c; 12 calls; ?, frame; unchanged in: 2.2<br>tried 2026-12-26: the 4 bytes in front of sum += step are the long jump over the loop, so only the 3 in front of cell >> 4 are open. Compiled without a change of length: the assignment of cell inside the call, by a cast to t_map_point_2d, by its two members, a t_map_point_2d around the shift; cell = point = ... is 22 shorter; a frame of 0x5c has no place beyond 0x80; untried: none
- **tried** `-::t_cloud_of_confusion::ai_weight(const t_combat_creature &) const`<br>fireball.cpp; 0x17c bytes, there 0x182; 14 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: compiled with a second constant to multiply the result with (* 0.01 * 0.5): equal; Complete has only the one, and the value of the other is not known; untried: none

## map_renderer

- **tried** `t_map_renderer::t_impl::on_terrain_changed_helper(const t_vector_set<t_map_point_2d> &, const std::map<int, int> &, const std::map<int, int> &, t_clip_list &)`<br>map_renderer.cpp; 0x260 bytes, there 0x2ea; 24 calls, there 30; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: the editors of 1.0 and 2.2 have the code of Complete here, so no program shows the five calls of 2002 between the height of the column and the clip list (distances 20, 6, 27, 67 and 58 or 61); untried: none
- **tried** `t_map_renderer::subtile_hit_test(const t_screen_point &, t_map_point_2d &) const`<br>map_renderer.cpp; 0x260 bytes, there 0x293; 18 calls, there 19; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-25: open, only the editor calls it: 2002 has one assertion more, behind y. Compiled with assert(y >= 0 && y &lt; k_adventure_tile_height - level_top_y * 2): all 19 calls, the one distance in front of the assertion 5 bytes short, so its condition is another one (28 bytes, three comparisons or a longer one); within the bounds tile_top_y and tile_bottom_y it is 11 or 12 short; untried: none

## player

- **tried** `t_player::write(std::streambuf &) const`<br>player.cpp; 0x2ca bytes, there 0x1ee; 23 calls, there 17; ?, class, registers; unchanged in: 2.2<br>tried 2026-12-26: 15 forms more of the loops and the first two statements on the text without the part of Complete: i in each loop, unsigned, short or unsigned char, ++i, i += 1, i != k, a while loop, *(m_keys + i), the version in a local, the cast in the argument, the name with a return: none moves the register; untried: none
- **tried** `t_player::ai_calculate_resource_demand(int)`<br>player.cpp; 0x5ea bytes, there 0x5ed; 54 calls; frame; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all 54 calls at their distances but for 3 bytes: the last member of new_option (type) lies beyond 0x80 in 2002, so there are 4 bytes more in front of new_option. t_production_option itself is not larger: std::_Median, which takes three by value, has the length of 2002 with 0x38 bytes and not with 0x3c. No byte of the code belongs to the 4 bytes, so 2002 declares a local that it neither sets nor reads; its name cannot be told. Other names for the locals do not do it: creature under a name in front of new_option in the table moves the distances in front of push_back too

## sound

- **tried** `-::t_sound_player::update()`<br>sound.cpp; 0x29c bytes, there 0x1c0; 19 calls, there 14; frame, ?; clue: constant; unchanged in: 2.2<br>tried 2026-12-26: changed: the switch over the two halves and the question whether the sound still plays are Complete's; 2002 has in their place one call of the buffer whose answer nobody reads, which 1.1 of July 2002 has not. Compiled with one unsigned long status = 0 at the top, set to a number again in front of SetVolume, and if (status == 0) m_buffer->GetStatus(&status); behind the block: equal (0x1c0, 14 calls; ours 0x29c, 19). status = m_buffer->SetVolume(m_volume) and a second call with a member of the player behind the block is equal, too, so the words are not known
- **tried** `-::t_sound_player::create_buffer()`<br>sound.cpp; 0x1ff bytes, there 0x205; 21 calls, there 22; ?, registers; unchanged in: 2.2<br>tried 2026-12-26: changed: the third argument of t_direct_sound_object::create_buffer is a bool of the player (m_is_streamed; m_is_finished has the same length), not the flags, and exact in Complete. With it only what Complete changed is left: compiled without m_state = k_play_state_none and with create_events(m_buffer_size) behind the assert equal to 2002 (0x205, 22 calls; ours 0x201, 21)

## spellbook_window

- **tried** `t_spellbook_window::create_spell_icons(t_screen_point)`<br>spellbook_window.cpp; 0x10f0 bytes, there 0x10db; 144 calls, there 143; ?, frame, registers; unchanged in: -<br>tried 2026-12-26: the Chinese edition differs only by the localizer: a font 4 higher for the name of the spell and no shadow for it, with these two our text is the same there; without the shift of the cost and with one rectangle more behind image_rect, and with other names for six locals by their places (col, row_name, icon_bounds, charge_background, spell_rect, name_background_bounds; they stand in the source now, exact): 143 calls, all distances but one of 3 bytes: columns lies 4 bytes nearer than in 2002, so one more local of 4 bytes stood in front of it that no code uses
- **tried** `t_spellbook_window::all_spells_click(t_button *)`<br>spellbook_window.cpp; 0x6b bytes, there 0x71; 5 calls; frame; clue: param; unchanged in: offsets in 2.2<br>tried 2026-12-26: read again beside the other clicks of the window, and 12 single changes by the search: nothing nearer than before. Three int that nothing reads, or a third question of 9 bytes in the first condition (button != 0 twice) are equal to 2002 and exact in Complete; neither has a witness. A tester of 16 bytes is refuted: items_click makes the same t_spell_tester() and is equal to 2002 with 4 bytes; untried: none

## town_prison_window

- **tried** `t_town_prison_window::create_frames(const t_screen_point &, int, t_window *)`<br>town_prison_window.cpp; 0x837 bytes, there 0x82a; 73 calls; frame, ?; clue: param; unchanged in: -<br>tried 2026-12-26: 1109 compiled changes: nothing nearer than 77 of 104. By the frame, without the listener: button, name, hero, color and layer within 0x80, origin, position, rings and button_position beyond; left are 4 bytes less in front of one t_bitmap_layer_window and 12 more in front of one get_rect
- **ideas** `t_town_prison_window::t_town_prison_window(t_town *, t_adventure_frame *, t_window *)`<br>town_prison_window.cpp; 0x1460 bytes, there 0x141c; 181 calls, there 179; ?, signature; clue: listener; unchanged in: -<br>tried 2026-12-26: 2002 has a member m_frame of its own (Complete has it from the listener), no last argument of ok_dialog and one std::vector of pointers less (0x19 bytes and one call of a constructor; m_unknown_e4 or one of the four beside it): with these 178 of 179 distances. Left: 1 byte less in the statement of m_portrait, where the flag of its temporary is set, or al, 1 there and or ecx, 1 here: one register more or less was loaded in front of it with the same length, and m_flag and m_banner below agree again; untried: another parent of the portrait that is read through a near pointer (3 + 3 bytes for our 6 of this)

## windows_game

- **tried** `WinMain(HINSTANCE, HINSTANCE, LPSTR, int)`<br>windows_game.cpp; 0x343 bytes, there 0x48c; 47 calls, there 58; ?, registers, frame, signature; clue: constant, param; unchanged in: 2.2<br>tried 2026-12-25: compiled with the list of the arguments in the debug form: these 30 calls equal; the mutex and the version are Complete's; left: three strings and a local of more than 100 bytes, two calls behind create_window, the use of both parts of each argument (two calls) and a call in front of DirectDrawCreateEx, not known; untried: none
- **tried** `set_resolution(int, int, bool, bool)`<br>windows_game.cpp; 0x39d bytes, there 0x3a5; 22 calls, there 23; ?, registers; unchanged in: 1.0, 2.2<br>tried 2026-12-26: 140 forms in one compile: a call without arguments, one with one loaded argument (cdecl, stdcall, of main_window), an answer kept or asked, a copy of a parameter, a test of a constant, in every order with get_main_window and g_changing_resolutions = true: none equal. Nearest, each with every later register right: main_window, a stdcall function of one loaded argument, the flag (3 too long); the same as cdecl (6 too long); a test of a constant, a plain function, the flag, main_window (the 6 bytes of the test too many, 1 short in front of set_visible). So 2002 = ours + a call at +53 with nothing in front of it + one register load + one byte in front of set_visible

## adv_altar

- **tried** `t_adv_altar::select_skill_for_computer(t_army &)`<br>adv_altar.cpp; 0x2ab bytes, there 0x2d5; 21 calls, there 22; signature, ?; unchanged in: 2.2<br>tried 2026-12-26: learn_skill and update_class with the bool of 2002, else assert(false); behind the block of best_hero and an int set to a constant in front of destroy(): the whole unit is equal to 2002. The assertion can have any condition of 6 bytes, the int is not known, so neither is in the source; untried: none

## adv_blacksmith

- **tried** `t_adv_blacksmith::create_items_list()`<br>adv_blacksmith.cpp; 0x51d bytes, there 0x44a; 52 calls, there 43; other parameters in 2002; frame, ?, registers; unchanged in: 2.2<br>tried 2026-12-25: compiled with arrays of t_artifact_type for the three arrays of artifacts and with one class: 40 of 43 distances equal. Left: 36 bytes and one call between the test at the start and get_allowed_artifacts (38, 20, 25 there; 29, 18 here), not known; Complete has nothing there; untried: none

## adv_object_model

- **tried** `t_adv_object_model_base_base::write_footprint(std::streambuf &) const`<br>adv_object_model.cpp; 0x1b9 bytes, there 0x1c0; 12 calls; ?; clue: constant; unchanged in: - (no address in Complete)<br>tried 2026-12-26: equal to 2002 with int i = 0; behind the third put, as if left over from the loops that write_bool_array has now; nothing reads it and nothing tells the name, so it is only noted (the function is not in Complete)

## adventure_enemy_marker

- **tried** `t_adventure_enemy_marker::mark_enemy(const t_army *, const t_adventure_path_finder_enemy_data_view &, t_skill_mastery)`<br>adventure_enemy_marker.cpp; 0xabc bytes, there 0xac8; 46 calls; ?, registers; unchanged in: -<br>tried 2026-12-26: 46 calls as in 2002 and every distance but one: six locals belong to the whole function, a second t_adv_map_point that is never used stands behind new_point.move_cost, and the names start, local_map and enemy_can_attack give the frame; Complete stays exact. Left: 13 bytes and one register load more between opposite() and that object. With bool is_diagonal = (direction & 1) != 0 and !(direction & 1) at the corner everything is equal to 2002, but then Complete is 99.47: it and 1.1 keep the int for the corner. 4668 forms of the two locals (24 equal, five spellings of them built: 85 to 99.47) and 336 unread locals and empty tests, none; untried: none

## adventure_events_mover

- **tried** `t_adventure_event_mover::preprocess_path(const t_adventure_path &, t_level_map_point_2d)`<br>adventure_events_mover.cpp; 0xec bytes, there 0xf7; 6 calls; frame, ?; clue: local; unchanged in: - (no address in Complete)<br>tried 2026-12-26 again, decoded first: the same answer, 3 bytes for the local and 5 + 3 for a load into EAX from a variable outside and the store; the headers of the unit declare no such int but k_tile_size, which has no sense here; untried: none

## adventure_events_set_owner

- **tried** `t_adventure_event_set_owner::t_adventure_event_set_owner(t_army *, int)`<br>adventure_events_set_owner.cpp; 0xc3 bytes, there 0xca; 4 calls; ?; clue: constant; unchanged in: - (no address in Complete)<br>tried 2026-12-25: m_is_valid = true; in front of m_object_id makes it equal (0xca, 4 calls), as would any one bool member; not equal are an int const, an int local and m_unknown_34 = 0. Nobody calls the constructor in Complete, and neither 1.0 nor the Mac has it, so which member it was cannot be told and it is not in the source; untried: none

## adventure_sounds

- **ideas** `handle_adventure_sound_minimization(bool)`<br>adventure_sounds.cpp; 0x2a9 bytes, there 0x2b1; 28 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: four forms more that store minimized in a second static or in was_minimized behind the loop: 9 bytes for the 8, none exact; untried: which global goes into an unread local

## army_dialog_garrison

- **tried** `t_army_dialog_garrison::get_artifact_pile_position(t_adv_map_point &, t_counted_ptr<t_adv_artifact_pile> &)`<br>army_dialog_garrison.cpp; 0x29f bytes, there 0x2bb; 11 calls, there 12; ?; clue: assertion; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all changes of one statement and their joins: none identifies the assertion; untried: none

## army_mover

- **tried** `t_army_mover::enter_new_square()`<br>army_mover.cpp; 0x546 bytes, there 0x822; 42 calls, there 69; ?, frame, registers; unchanged in: 2.2<br>tried 2026-12-26: with a second assertion (m_steps_left > 0 or another int against 0), a third point without a value behind start and end, the steps written out as in the 1.1 of July 2002 (0x532cc0) and t_level_map_point_2d const& position in front of them, which update_active_sounds gets: 69 calls, all distances but two of 3 bytes: difference lies far in the frame there, though all named locals together take 0x74 bytes. (end - start) * m_scale without the local is wrong (the factor is loaded too early), t_screen_point const& difference has the first 3 bytes and then 3 too many; all of them are exact in Complete. Changed by Complete: play_walking_sound

## attackable_obstacle

- **tried** `t_attackable_obstacle::place(t_battlefield &, const t_map_point_2d &)`<br>attackable_obstacle.cpp; 0x1a2 bytes, there 0x1b7; 17 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 57 forms more, the quotient or the rest in a local of six types with % 2, & 1 and % 2u: the nearest is 6 bytes off (short); the signed % 2 has the 9 bytes but never Complete's code; untried: none

## basic_dialog

- **tried** `t_basic_dialog::add_display_window(t_window *, const std::string &)`<br>basic_dialog.cpp; 0x1d1 bytes, there 0x1e7; 21 calls; ?; unchanged in: 2.2<br>tried 2026-12-26: int length = caption.length(); as in set_text (now in the source) and int width; if (length > 20) width = 160; else width = 80; behind it, with 160 left in the call: equal (0x1e7, 21 calls), and Complete exact. The three numbers are not known, so the second statement stands in a comment. length() * 10 + 40 limited to 160 is equal, too. Not: ?: (-1 and +2), width in the call (+1 or +3 and a register), length * 10 limited (-3); untried: none but the numbers

## battlefield

- **ideas** `t_battlefield::get_placement_points(const t_map_point_2d &, t_combat_creature &, int)`<br>battlefield.cpp; 0x2e7 bytes, there 0x2e8; 32 calls; ?; unchanged in: offsets in 1.0, 2.2<br>tried 2026-12-26: 240 forms of the last loop (for, while, for without a condition; eight texts of the comparison; the answer of erase put into current, place or nothing; place++ and ++place; braces): the flag of the returned list stays in EAX, 1 byte short. The registers go round in the order of their use, so 2002 used one or two more, or fewer, somewhere behind the last answer of a call and in code of the same length; untried: the first loop with the same length and another number of registers

## bitmap_group_window

- **tried** `t_bitmap_group_window::set_bitmaps(const t_cached_ptr<t_bitmap_group> &, int)`<br>bitmap_group_window.cpp; 0x183 bytes, there 0x18f; 22 calls; frame; unchanged in: - (no address in Complete)<br>tried 2026-12-26: equal to 2002 with 12 bytes between point = ... and m_origin = ...; four forms have them, and nothing says which it was: a copy t_screen_point position = point, read by rect + position or by nothing; point.x = rect.left and point.y = rect.top; two ints of the point. No release has the function; untried: none

## combat_path_finder

- **tried** `t_combat_path_finder::generate_paths()`<br>combat_path_finder.cpp; 0x856 bytes, there 0x856; 31 calls; ?, registers; unchanged in: -<br>tried 2026-12-26: with get_direction_offset(direction) for the table, a cost of 16 bits, and attack_distance and is_in_attack_reach set before the cost in both parts for an attack 3 bytes are left between the test of is_obstacle and the second push; table, 32 bits and order are those of Complete. 34 forms of that part: a local for the old cost (int +0, unsigned short 10 longer, short 1), one for the new cost (6 to 7 longer), the comparison turned or as a difference (2 bytes), == true at a bit (1 byte each), a chained assignment into cost or blocked_cost (5 to 6 longer), nested tests, + 0, 1 + 1: none. The part behind it stays equal only if the number of registers used up there does not change (mod 3), so the 3 bytes are one more operation on a register with a small number, or its store. 1.1 has old.cost > movement and (direction & 1) + 2 twice, as Complete; old_data.cost >= movement + 1 is equal, but nothing speaks for that text; untried: none

## combat_spell_single_target

- **tried** `-::t_town_gate::begin_casting()`<br>combat_spell_single_target.cpp; 0x424 bytes, there 0x3fc; 43 calls, there 45; signature, ?, registers, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: not compiled in 2002's form; left: behind the end of the first test 2002 has other calls (1c f 21 f 8 11, then begin_spell at 25) where Complete reads t_combat_escape_data; f and 21 fit a pointer that is tested for 0 and a virtual function of it; the four texts stand behind three tests (25 9, 1e 9, 19 9, c 9) and not in a switch, and ok_dialog has one argument less (-2 twice); its battlefield has find_nearest_town(bool, bool &, bool &) const, which Complete has not and which may be one of the calls, not proven; untried: none

## creature_bank

- **tried** `t_creature_bank::set_reward()`<br>creature_bank.cpp; 0x265 bytes, there 0x264; 14 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: all changes of one statement: none nearer; untried: none

## creature_info_window

- **ideas** `t_creature_info_window::t_creature_info_window(const t_screen_point &, const t_creature_array *, t_skill_mastery, t_layout, t_window *)`<br>creature_info_window.cpp; 0xb9f bytes, there 0xbae; 106 calls, there 108; ?, registers; unchanged in: 1.0, 2.2<br>tried 2026-12-26: changed: all calls and all distances of 2002 but one byte (0xbad, there 0xbae: `or eax` for `or ecx` at the portrait, a register) with the names that stand here now and these four differences: an unused point at the top in place of portrait_position (frame_origin in the trial), t_screen_point portrait_position(0, 0) in front of ring_point and no zeros in front of the loop, ring = 0, and an unused point behind it in the loop. 1.0 to Complete have the zeros at the top and in front of the loop, so 2002 stood on a branch of its own; the form gives 90 in Complete. Untried: what turns the register at the portrait (type of window, arguments of the point: no)

## default_artifacts

- **tried** `get_definitions(int &)`<br>default_artifacts.cpp; 0x498b bytes, there 0x3c4c; 879 calls, there 740; ?; unchanged in: -<br>tried 2026-12-26: changed: the Brimstone Breastplate was get_magic_armor(k_spell_fire_shield), as the armors of the four magics, where Complete has get_armor(200) &lt;&lt; get_ability(k_ability_fire_shield), and the table ended with the Grail: without the 16 artifacts from the Cloak of Darkness on equal (0x3c4c, 740 calls)

## dialog_file

- **ideas** `t_dialog_file::create_buttons(t_window *, t_screen_point)`<br>dialog_file.cpp; 0x1031 bytes, there 0xf9a; 146 calls, there 138; ?, frame, registers; clue: param; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of position and layer with the second point in the form

## dialog_garrison

- **tried** `t_dialog_garrison::create_garrison_window()`<br>dialog_garrison.cpp; 0x141f bytes, there 0x1385; 178 calls, there 175; ?, registers, signature; unchanged in: -<br>2026-12-26: the number of names in front decides whether the block for a foreign garrison stands behind the return, as in Complete, or in front of it; no expansion turns. Measured on 2e684694c: both compilers want any number but 0, 5 and 61 more, modulo 64. The missing name was t_creature_array_window::set_disabled, which 2002 has

## dialog_teleporter_entrance

- **tried** `t_dialog_teleporter_entrance::init_dialog(t_level_map_point_2d_list, std::vector<std::string>, int, const std::string &, const std::string &)`<br>dialog_teleporter_entrance.cpp; 0x184f bytes, there 0x18d3; 225 calls, there 226; other parameters in 2002; frame, class and frame, ?; unchanged in: -<br>tried 2026-12-25: exact with both; compiled with t_adventure_frame* as the first parameter, without `point`, and with the offset computed for each map in the loop from two calls that fit width() and height(), (a - rect.width()) / 2: 226 of 226 calls. Left: places of variables in the frame, and what the debug build sets in front of the loop's sprintf, 40 bytes, as four numbers would have. Complete has `point` at the head of the function: every other form tried falls to 80..87; untried: none

## draw_terrain

- **ideas** `enumerate_tile_points_within_screen_rect(t_map, int, const t_screen_rect &, const t_screen_point &, t_func)`<br>draw_terrain.h; 0x3c3 bytes, there 0x3e0; 21 calls; ?, frame; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 25 forms. 1.1 (0x31b460) has the code of Complete, so one text gave both. Equal to 2002 between the constructor of row_point and get_screen_point is only row_point.column written directly, the product in front of + x, then row_point.row (54 bytes; also with row_point.row in place of row_sum); that is exact in the battlefield window, but in the four functions of the map renderer sub and mov change places (99.31). In front of the constructor 13 bytes are missing: the ternary has to stay (each if gives 95), so a local for it (6) and a constant such as half the width of a tile (7), or the sums split in two (4 and 6); each of them leaves Complete at 99.31. Untried: size, x and y beyond 0x80 (3 bytes for each mention), with sema frame made to take templates

## estimate_outcome

- **tried** `get_outcome_text(t_creature_array &)`<br>estimate_outcome.cpp; 0x240 bytes, there 0x254; 22 calls, there 23; frame, ?; clue: local; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all changes of one statement and their joins: nothing better than the call of the note below; untried: none

## font

- **tried** `t_font::wrap_text(t_string_vector &, const char *, int) const`<br>font.cpp; 0x41e bytes, there 0x423; 43 calls; frame, registers; clue: param; unchanged in: 1.0, 2.2<br>tried 2026-12-26, read as a sentence: the 28 bytes behind the loops fit only three ways: one addition of two registers (new_width += gap + word_width, or a sum of all three), the same with gap itself as the sum, or the test and the addition each with gap + word_width. All 249 such forms with the copy of an int at the top are equal to 2002 and none is exact: the release changes gap by itself (add edi, ebp), which in the source takes 29 bytes with any spelling (47 forms, also gap += word_width inside the test, exact in the release). Nearest: int new_width = line_width behind word_width, new_width += gap + word_width; if (new_width &lt;= width) line_width = new_width: two instructions differ. 365 forms; untried: none

## game_application

- **tried** `t_game_application::update_cursor(t_window *, const t_screen_point &)`<br>game_application.cpp; 0x1ec bytes, there 0x1f5; 33 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 197 compiled changes: && main_window != 0 leaves 3 bytes, for main_window is a local near the frame; a global has them, and which one is not known

## game_window

- **ideas** `t_window::open(const t_screen_rect &, t_window *)`<br>game_window.cpp; 0xc8 bytes, there 0xe6; 8 calls, there 9; frame, ?; clue: constant; unchanged in: 1.0, 2.2<br>tried 2026-12-26 again, decoded first: the branch is the question, 12 bytes of arguments, a call, 3 bytes, a jump of 2, and one more local of 4 bytes. if (!(!is_open() \|\| (_assert(text, file, line), 0))) return; in 11 spellings: the first distance fits, the second is 6 or more too long, for the 0 is tested. An _assert in an if with an empty else, or with return, has both; untried: a debug macro of the project with a local of its own

## gateway_base

- **tried** `t_gateway_base::teleport_army(const t_gateway_base &, t_army *, t_adventure_frame *, bool, const std::string &, t_handler_1<t_army *>)`<br>gateway_base.cpp; 0x1176 bytes, there 0x10b2; 199 calls, there 191; frame, signature, ?; unchanged in: 2.2<br>not looked at 2026-12-25 in the round for the forms of 2002; untried: none

## get_artifact_damage_modifier

- **tried** `get_artifact_damage(const t_hero &, bool, std::vector<int> &)`<br>get_artifact_damage_modifier.cpp; 0x8d bytes, there 0x94; 6 calls; ?; clue: constant; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: with an int set to a constant behind the visitor and never read (int total = 0;) equal to 2002 (0x94, 6 calls), and Complete stays exact with it; used for the result (total = or += visitor.get_damage(damage)) it is not equal. t_magic_weapon_visitor::get_damage sums in such a total itself, so the loop perhaps stood here first. Neither name nor value has a witness (1.1 is optimized), so it is only noted

## linkage_data

- **tried** `t_linkage_data::read_from_map(std::streambuf &)`<br>linkage_data.cpp; 0x1d2 bytes, there 0x1e3; 13 calls; ?, registers; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: a switch (version) behind both branches with default: return false; first and case 0: break; has the 19 bytes, too, but turns the registers in Complete; with case 0 first 4 bytes too many; a loop from version to the oldest one 2 too few. What the copy is, is not known: 1.1 (0x2f6230) has the code of ours

## mage_guild_window

- **ideas** `t_mage_guild_window::create_spell_icons()`<br>mage_guild_window.cpp; 0x10a3 bytes, there 0x109a; 151 calls; frame, ?; unchanged in: -<br>tried 2026-12-26: read by the lengths: where layer is 0, 2002 does not call get_type() but a function with three constants and without a test (20 bytes; assert(false) and assert(0) have 26, _assert("...", __FILE__, __LINE__) fits), with layer near; then the message takes the name, k_town_keyword of a near local (alignment) and k_town_keyword of a far one: that is town_type, the first local, which nothing else reads. In the source now, exact. By the frame layer lies within 0x80, spell_background_rect and town_type beyond (other names). Left: 29 bytes from the last ~string to the next call and 37 from there to the string for frame: behind get_rect there is no room for the copy of a rectangle (8 bytes in place of 23), and 9 bytes more in front of it; untried: rect made anew in the loop, an increment in front of it

## main_menu

- **tried** `t_main_menu::net_join(const std::string &, const t_network_address &, const std::string &)`<br>main_menu.cpp; 0x65c bytes, there 0x4b2; 87 calls, there 53; other parameters in 2002; ?, registers, signature; unchanged in: 2.2<br>tried 2026-12-26: written after the 1.1 of July 2002 (0x708b80): the session as in net_host with start_join, two dialogs new t_basic_dialog(this) with title, text and cancel button, the answer in one int, m_message_dialog = 0 behind the first, net_drop("Join Abandoned") at the end: 52 of 53 calls at their distances. Left: between the last run_modal and net_drop 2002 has 33 bytes, a call on a member of the menu with an answer that is tested (as if (m_session) would be) and 10 to 15 bytes in front of it that 1.1 does not have. The function is Complete's own by now

## memory_buffer

- **tried** `t_memory_buffer::merge_buffers_for_read()`<br>memory_buffer.cpp; 0xc6 bytes, there 0xc9; 10 calls; frame; clue: local; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: all changes of one statement: only a local of 4 bytes that nothing reads is equal, and it is without a witness; untried: none

## metatile_map

- **tried** `t_metatile_map::t_impl::t_impl(const t_abstract_tile_map &, long)`<br>metatile_map.cpp; 0x2db bytes, there 0x2d6; 14 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: none

## ownable_garrisonable_adv_object

- **tried** `t_adventure_map::is_land(const t_level_map_point_2d &) const`<br>adventure_map.h; 0x31 bytes, there 0x73; 3 calls, there 5; ?, registers; unchanged in: - (no address in Complete)<br>tried 2026-12-26: changed: Complete moved the body to t_abstract_adventure_tile::is_land. The body of 2002: int sides = 0; int i; tile = get_adv_tile(point); terrain = tile.get_terrain(); and the rest as in the tile. Compiled in adventure_map.cpp with the two locals behind the terrain: the size (0x73) and five calls, one distance of 7 on the other side of get_adv_tile; at the top they give all five. They look like what stayed behind when the loop became sum_land_transitions; their names are ours. is_river has the same length

## quest_site

- **tried** `t_quest_origin_site::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>quest_site.cpp; 0x4c4 bytes, there 0x4e3; 37 calls; signature, frame; unchanged in: -<br>tried 2026-12-26: changed: 0x4e3 bytes and all 37 calls equal with the two assertions that stand here now, with execute() virtual, as the debug objects have it (UBEX), and with one local of 4 bytes more, which nothing names: an int that nobody reads and a bool for the answer of the first evaluate() are both equal; without it 3 bytes less at two uses of the first expression context. Untried: none

## random_town

- **ideas** `t_random_town::preplacement(t_adventure_map &, int)`<br>random_town.cpp; 0x332 bytes, there 0x34d; 33 calls, there 34; ?, registers; unchanged in: 2.2<br>tried 2026-12-26, read as a sentence: between get_link_alignment() and the next call 14 bytes for the test of 12, behind that call 2 more, so perhaps one jmp of 2 bytes in each (a question of its own for each of the two values); behind get_alignment() 15 bytes of arguments, a call that is not in the release, 3 bytes of cleaning up and the store of its answer in m_type (9), or no cleaning up and m_type from a local (12). The program of July 2002 and the one of January 2003 read the member of the player and store it, no trace of the call; read from the bytes, nothing compiled this time; untried: a cdecl function of 2002 with a town type as its answer

## sanctuary

- **tried** `-::t_dialog_sanctuary::t_dialog_sanctuary(t_adventure_frame *)`<br>sanctuary.cpp; 0xbf6 bytes, there 0xbce; 106 calls, there 105; other parameters in 2002; ?, registers; unchanged in: -<br>tried 2026-12-25: compiled without the base t_adventure_frame_listener: all 105 calls at the distances of 2002; untried: none

## scale_bitmap

- **ideas** `draw_scan_line(const t_bitmap_layer_24 &, int, t_int_pixel *, int, int)`<br>scale_bitmap.cpp; 0x30a bytes, there 0x34b; 9 calls, there 10; ?; clue: assertion; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26, written from the distances: 24 of 186 left (+19 between palette.begin() and get_alpha_mask(), +5 behind the assertion). What fits exactly: the offset is read from a local copy of the row (t_bitmap_row line = *row, 14 bytes; or an int offset, then +5 there), data = get_data() + offset; alpha_ptr = 0; the constructor of color; pixel_weight, max_weight, alpha = 15; alpha_depth = ; one more int set to 0; palette = ; and in the loop behind alpha_weight an assert of one local with 0 on a line beyond 127. The release is not exact with the copy nor with the int, so these are of 2002 alone or have another spelling; a bool for alpha_depth == 4 has 18 of the 19 bytes; if width = right - left counts, S1 fits, too, and the loop does not. 26 forms and two climbs; untried: a spelling of the copy that the release does not see

## simple_dialog

- **tried** `yes_no_dialog(const std::string &, t_screen_point, bool)`<br>simple_dialog.cpp; 0x26 bytes, there 0x13b; 2 calls, there 17; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-26: changed: 2002 has only the one with a text and a point, and there it has the body that Complete has in the one with four parameters: with the cancel button, the text, the ok button, open and run_modal, without the default result: equal (0x13b, 17 calls)

## simulated_combat

- **tried** `t_simulated_combat::choose_action(t_simulated_combat_creature &)`<br>simulated_combat.cpp; 0x32e bytes, there 0x332; 34 calls; frame, registers; unchanged in: 2.2<br>tried 2026-12-26: 36 forms by hand and 257 changes of the best. Only one byte is left in front of the first can_shoot() with bool can_shoot = distance != 0; if (!creature.can_shoot()) can_shoot = false; and at the end can_shoot = target->get_range_effect(...) >= range_effect (15 spellings of the first: one byte less, or three), but that is not the code of Complete (80). What 2002 has there: 13 bytes with one register load where ours has 10 without; with the load the other two distances come right by themselves when the end is kept as a value; untried: none

## sorted_clip_list

- **ideas** `quadnode_intersect_with_rect(t_quadtree_node &, t_screen_rect &)`<br>sorted_clip_list.cpp; 0x41 bytes, there 0xb1; 0 calls, there 3; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: read by the lengths, nothing compiled: with five or more dwords of locals the prologue is 0x16, and each of the two calls has 13 bytes in front of it, as a member function of a local that gets eight bytes by value through a pointer (3 + 3 + 1 + 2 + 1 + 3), so the two may make a local from node.area and from rect; no std::max and no contains has that length. Behind them stand 98 bytes, 32 for four comparisons of locals or 54 for our four; untried: a class of its own for the two sides of a rectangle

## split_creatures_dialog

- **tried** `t_split_creatures_dialog::t_split_creatures_dialog(t_creature_type, int, int, t_adventure_frame *, int, int)`<br>split_creatures_dialog.cpp; 0xe17 bytes, there 0xd7c; 129 calls, there 123; other parameters in 2002; ?, frame; unchanged in: -<br>tried 2026-12-25: exact with both; compiled with the parent window in place of the frame, without the listener and the interruption, and with add_text(format_string(...), "title") as the title: all 123 calls. Left: three times 3 bytes for the temporary with "title", which lies less than 0x80 from ebp there; untried: none

## stationary_combat_object

- **ideas** `t_stationary_combat_object::place_during_read(t_battlefield &)`<br>stationary_combat_object.cpp; 0x8c bytes, there 0xcc; 7 calls, there 11; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: read by the bytes once more, nothing compiled. The prologue is 1 byte shorter than ours of three dwords, so the frame has five and EDI is saved; then the end has 11 bytes and not 13 behind the last of the four calls: 2 bytes are left there, and an assertion would leave the 3 of its add esp. So the last call takes its arguments off by itself, and the four calls are no assertion. The second has 11 bytes in front, 9 of them the length of m_compound_object, the third 2, the length of mov ecx, eax; untried: a function of the compound object in a second branch, with a jump of 2 bytes in front of the first and the last

## summon_obstacle

- **tried** `-::t_summon_smoke::impact(t_counted_ptr<t_combat_creature>, t_map_point_2d)`<br>summon_obstacle.cpp; 0x50f bytes, there 0x515; 56 calls; frame; unchanged in: 2.2<br>tried 2026-12-26: every distance but the two uses of the temporary cached pointer is equal, so the four bytes more in the frame are a local that is not even set: a copy of a parameter would cost six bytes somewhere. With such an int or bool the size is that of 2002 and the code of Complete another one; untried: none

## town_list_window

- **tried** `t_town_list_window::update()`<br>town_list_window.cpp; 0x45c bytes, there 0x47a; 49 calls; ?, frame; unchanged in: offsets in 1.0, offsets in 1.1, offsets in 2.2<br>tried 2026-12-26: read once more. The 3 bytes behind the constructor of position are not count = 0 beyond 0x80: all other uses of count are equal, so it lies near. They are as long as the result of a call kept in a local (mov [ebp-n], eax), which the constructor does not have. An unread int = m_selected - m_first_visible in front gives the 27 bytes, and both programs stay as they are; nothing gives the 3, and nothing names the first; untried: none

## turn_duration_timer

- **tried** `t_turn_duration_timer::on_idle()`<br>turn_duration_timer.cpp; 0x99 bytes, there 0x49; 7 calls, there 3; ?; unchanged in: 2.2<br>tried 2026-12-26: changed: the unit turn_duration_timer did not exist in 2002: the class stood in adventure_frame.cpp, with a constructor without parameters and init(frame) (0x41 and 0x40 bytes), without a window, suspend() or on_time_expired(), and t_adventure_frame had reset_, pause_ and unpause_turn_time(). Its on_idle (0x49, 3 calls) fits if (m_map == 0 \|\| a bool \|\| m_map->f() == 0) return; and one more call; Complete wrote the class anew

## Doubt: called a change of Complete, but 1.1 has the code

In 14 of the 1,195 functions that Complete changed by their notes, the program of July 2002 has Complete's code to the byte. So the release did not change. Either the difference leaves no trace in a release, as an assertion or a test that the call makes itself, or the branch of 2002 changed the function and Complete does not descend from that, or the form is ours to find.

- `t_academy::ai_value(const t_adventure_ai &, const t_creature_array &, int) const` (academy): changed: a form of the debug build's branch alone; 1.0, 1.1, January 2003 and Complete pass the 1000. Compiled with hero->get_experience_needed_for_next_level() for the experience and the variable unused: equal; the reference to the stack and the nested condition come from there
- `t_adventure_event_update::write(std::streambuf &)` (adventure_events_update): m_has_new_model is Complete's, else equal to 2002; compiled so: equal
- `t_saved_combat::get_battlefield()` (adventure_map): changed: as in 2002, only the member's place differs
- `t_artifact_value_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect &)` (ai_value): changed: (25 December, see below: the version of 2002 is compiled and equal) exact in Complete; 99.99 against the Chinese edition (87.48 before), left there: the destructor call at +0x3f5 leads to ~set and with us to ~_Tree. 1.0 and 1.1 have the code of Complete: const sets, iterators without a value in the declaration; the debug build has another version of the function. As it was before (sets not const, iterators with their value) compiled without Complete's silence in the last case (2002 has one more local set to a constant beside best, and behind the loop adds hero->ai_value() times one factor to m_value): equal; whether the factor is a constant, or best times that local, the bytes do not tell; July 2002 has the present form; untried: none
- `t_army_mover::activate_trigger()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_enemy_army_attack::activate_trigger()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal; the angle is a local
- `t_enemy_army_attack::on_end()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_combat_path_finder_base::get_path(t_map_point_2d, t_combat_path &)` (combat_path_finder_base): compiled without the 32 bits of the cost: equal
- `set_pixel_masks(unsigned short, unsigned short, unsigned short)` (convert_16_bit): changed: 2002 sets variables here that no release sets (g_inverse_green_16_bit_mask_shifted and the two shifts lie in the .bss of all of them and nobody writes them). The nearest text of 2002 of 3,672 compiled ones: g_inverse_green_16_bit_mask_shifted = ~g_green_16_bit_mask_shifted, then g_num_red_green_forward_shift = the sum of two counts, g_num_reg_green_backward_shift = the third, and both shifts of the last mask by the first of them: the distances from the first count on are 0x14, 0x19, 0x3a where 2002 has 0x14, 0x18, 0x3a, and 0x4d in front for 0x4c; 8 bytes at the start are open
- `read_traits()` (creature_traits): compiled without the members enabled and expansion of t_creature_traits, their two assignments and the two loops behind the table: equal; these two members are also the 36 bytes more of operator=. set_creature_dwellings, set_portraits and set_abilities are in 2002, too
- `t_hero::get_sound(t_adv_actor_action_id)` (hero): tried 2026-12-26: if (m_bonuses[...] == 0) return sound.get(); return t_creature_stack::get_sound(action);, or the other way round: equal. Within one byte of the start a hero has only the bonuses, the two lists of bonuses with an end and m_raw_adventure_movement_left, a float, which would be longer; so it asks a bonus, and which one no length says. The 1.0, the 1.1 and Complete have the single return, so it is their change
- `-::wrap_draw_helper(t_abstract_bitmap<unsigned short> &, t_screen_point, const t_source &, t_screen_point, t_screen_point, t_func)` (map_renderer): changed: a form of the debug build's branch alone; 1.0, 1.1 and Complete have the formula of positive_modulo. Compiled with x %= width; if (x &lt; 0) x += width; for both coordinates, and with size.y copied into a local that the outer loop counts down (6 bytes): equal, 15 calls
- `t_new_map_line::~t_new_map_line()` (new_map_dialog): made by the compiler; Complete's code proves the members of the class
- `-::clamp_to_map(int, const t_screen_point &, t_map_point_2d &)` (transition_calculator): tried 2026-12-26: equal and exact in two ways, both without a reason: the last sum without a name and the 1 of the last line with one; the 1 with a name and the distance written out; untried: none

## Made by the compiler

Destructors, copies and `=` have no text. A member or a base that Complete has more, or fewer, changes them; the reason goes into `config/reviews/debug_map.tsv`, cause `calls` or `size`.

| Function | Unit | Calls | There | Bytes | There |
| --- | --- | ---: | ---: | ---: | ---: |
| `t_hero::t_hero(t_hero const &)` | hero | 17 | 15 | 1306 | 1264 |
| `t_hero_carryover_data::t_hero_carryover_data(t_hero_carryover_data const &)` | carryover_data | 6 | 6 | 499 | 496 |
| `t_map_header::operator=(t_map_header const &)` | campaign_file_header | 8 | 8 | 507 | 480 |
| `t_script_artifact_action::t_script_artifact_action()` | script_artifact_action | 3 | 3 | 104 | 128 |
