<!-- Written by `homm4 sema open --write-readme`; do not edit. -->
# Forms of 2002

The debug build of 28 October 2002 survives as a linker map: the size of each function and the places of its calls. A function of ours that differs there has a form that the developers did not write, or Complete changed it. This page is the memory of that work: what is left, and what was compiled already with which result, so that nobody compiles the same form again. [How to read the map and which forms worked](../matching/README.md#forms-of-2002).

The notes come from the ledger, `config/inlines/read/FILE.tsv`. Write one with `homm4 sema inlines --read --again --note 'tried DATE: the forms, with what each gave; untried: the next idea' FUNCTION`, and this page again with the command above. `homm4 sema open UNIT` shows one unit with its objects as they are.

| Functions that 2002 has too | |
| --- | ---: |
| equal to 2002: the size and every call | 10,391 |
| changed by Complete: compiled without the change it was equal, or a release or a class proves it | 1,199 |
| [explained](#explained): equal to 2002 with something of the debug build alone, so it is not in our source | 20 |
| open: looked at, with an idea that nobody compiled | 14 |
| open: never looked at | 0 |
| open: tried out, no idea left | 29 |
| of those that Complete changed, 1.1 of July 2002 has the code to the byte: [doubt](#doubt-called-a-change-of-complete-but-11-has-the-code) | 12 |
| of all these, with other parameters or another result in 2002: 82 equal, 262 changed by Complete, 1 explained, 2 open (0 never looked at) | 347 |
| made by the compiler for a class that differs, [no reason written](#made-by-the-compiler) | 4 |
| initializers of variables that differ, most often tables with other entries; not looked at one by one | 3 |
| of 2002, not in our source, and not explained | 6 |

All debug objects were made from the sources as they are.

"Unchanged in" names the older programs that have the code of our text. The source of the debug build is that of the 1.x versions. So a function that stands in 1.0 of March or in 1.1 of July 2002 has not changed, and its difference is ours to find. If only 2.2 of October 2002 has it, the add-on can have changed it. "offsets": the same instructions, but a class has grown. "perhaps": the same code, but so short that it can be another function. "no address": Complete has no code of its own for it.

A clue is a length that had one cause wherever somebody found it; `homm4 sema open --clue NAME` lists its functions:

| Clue | What to try first | Open functions |
| --- | --- | ---: |
| param | 10 bytes more, or 6 with a short jump, in a condition: one more `&& param != 0`. The release drops it where the function has returned for it | 6 |
| nesting | 1 byte at the first condition that differs. Fewer: the body stands inside the condition (`je` over it, 6 bytes). More: the test ends in return or continue (`jne` and `jmp`, 7 bytes) | 0 |
| local | 3 bytes in front of the first call: one local more or fewer, often one variable for two loops | 1 |
| rows | 7 bytes more where a loop begins: `offset.column = 0;` in front of `for (offset.column = 0; ...)` | 0 |
| constant | 7 bytes more elsewhere: `int const k_x = N;` in the function | 4 |
| players | two calls more of 7 bytes at get_player(i): `*m_map->get_players()[i]` | 0 |
| assertion | one call more and 26 to 33 bytes: an assertion. 26 or 29 for a local or `false`, 28 or 31 for the first member of a parameter, 29 or 32 for another member; the higher number is a line above 127 | 0 |
| listener | the base t_adventure_frame_listener, only in Complete, and something else besides | 0 |

| Unit | Equal | Changed by Complete | Open | Ideas | Never | Tried |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [combat_window](#combat_window) | 43 | 35 | 3 | 1 | 0 | 2 |
| [town_window](#town_window) | 70 | 30 | 3 | 1 | 0 | 2 |
| [adventure_ai](#adventure_ai) | 137 | 27 | 2 | 0 | 0 | 2 |
| [adventure_path_finder](#adventure_path_finder) | 29 | 0 | 2 | 0 | 0 | 2 |
| [map_renderer](#map_renderer) | 205 | 11 | 2 | 0 | 0 | 2 |
| [windows_game](#windows_game) | 62 | 4 | 2 | 1 | 0 | 1 |
| [adv_blacksmith](#adv_blacksmith) | 1 | 2 | 1 | 0 | 0 | 1 |
| [adventure_events_mover](#adventure_events_mover) | 9 | 0 | 1 | 0 | 0 | 1 |
| [adventure_frame](#adventure_frame) | 78 | 62 | 1 | 1 | 0 | 0 |
| [adventure_sounds](#adventure_sounds) | 16 | 0 | 1 | 1 | 0 | 0 |
| [army](#army) | 96 | 11 | 1 | 0 | 0 | 1 |
| [army_mover](#army_mover) | 21 | 12 | 1 | 0 | 0 | 1 |
| [attackable_obstacle](#attackable_obstacle) | 13 | 0 | 1 | 0 | 0 | 1 |
| [battlefield](#battlefield) | 205 | 67 | 1 | 1 | 0 | 0 |
| [bink_wrapper](#bink_wrapper) | 18 | 0 | 1 | 1 | 0 | 0 |
| [combat_path_finder](#combat_path_finder) | 6 | 1 | 1 | 0 | 0 | 1 |
| [combat_spell_single_target](#combat_spell_single_target) | 221 | 3 | 1 | 0 | 0 | 1 |
| [creature_bank](#creature_bank) | 19 | 3 | 1 | 0 | 0 | 1 |
| [creature_info_window](#creature_info_window) | 14 | 1 | 1 | 0 | 0 | 1 |
| [dialog_file](#dialog_file) | 14 | 4 | 1 | 1 | 0 | 0 |
| [dialog_garrison](#dialog_garrison) | 9 | 4 | 1 | 0 | 0 | 1 |
| [draw_terrain](#draw_terrain) | 20 | 0 | 1 | 1 | 0 | 0 |
| [fireball](#fireball) | 54 | 3 | 1 | 0 | 0 | 1 |
| [font](#font) | 16 | 1 | 1 | 0 | 0 | 1 |
| [game_window](#game_window) | 127 | 1 | 1 | 1 | 0 | 0 |
| [gateway_base](#gateway_base) | 10 | 0 | 1 | 0 | 0 | 1 |
| [mage_guild_window](#mage_guild_window) | 19 | 2 | 1 | 1 | 0 | 0 |
| [main_menu](#main_menu) | 28 | 29 | 1 | 0 | 0 | 1 |
| [player](#player) | 82 | 25 | 1 | 0 | 0 | 1 |
| [random_town](#random_town) | 3 | 0 | 1 | 1 | 0 | 0 |
| [simulated_combat](#simulated_combat) | 58 | 6 | 1 | 0 | 0 | 1 |
| [sorted_clip_list](#sorted_clip_list) | 27 | 2 | 1 | 1 | 0 | 0 |
| [stationary_combat_object](#stationary_combat_object) | 29 | 7 | 1 | 1 | 0 | 0 |
| [summon_obstacle](#summon_obstacle) | 13 | 1 | 1 | 0 | 0 | 1 |
| [town_list_window](#town_list_window) | 18 | 0 | 1 | 0 | 0 | 1 |

## Functions that we lack

- `bitset<188>::operator[](unsigned int) const` in adv_shrine: every function of the file has the size and the calls of 2002, so the map does not tell which place needed it
- `t_counted_ptr<t_caravan>::get() const` in adventure_ai: one of the places that hand a caravan on as a pointer says get(), the others leave the conversion to the compiler; the same code and the same length, so the map does not tell which
- `t_random_number_generator::t_random_number_generator(long)` in adventure_map: the place that had it is not known
- `t_artifact_set::t_artifact_set(bitset<232> const &)` in adventure_map: the place that had it is not known
- `t_abstract_function_1<void, t_adventure_event_base *>::t_abstract_function_1<void, t_adventure_event_base *>()` in adventure_map: the place that had it is not known
- `t_counted_const_ptr<t_combat_creature>::operator*() const` in combat_creature: the variable or member of this type is not known

## combat_window

- **tried** `get_alternate_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: 1.0, 2.2<br>read 2026-12-26 for the count of register loads: it has no witness here. Behind the 20 bytes no instruction changes its length with the register (the loop has only imm8 and offsets of the frame, the table is addressed with 6 bytes by any register), so the count can neither refute nor confirm a form; the frame has 10 dwords or more either way. An array = { 0 } in place of memset has 19 bytes and no call, so it is out; untried: none that the sizes can decide
- **tried** `get_preferred_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: - (no address in Complete)<br>read 2026-12-26 for the count of register loads: it has no witness here. Behind the 20 bytes no instruction changes its length with the register (the loop has only imm8 and offsets of the frame, the table is addressed with 6 bytes by any register), so the count can neither refute nor confirm a form; the frame has 10 dwords or more either way. An array = { 0 } in place of memset has 19 bytes and no call, so it is out; untried: none that the sizes can decide
- **ideas** `get_terrain_weights(const t_adventure_map &, int *, const t_level_map_point_2d &, const t_map_point_2d &)`<br>combat_window.cpp; 0x23c bytes, there 0x26c; 21 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>read 2026-12-26 for the count of register loads: no witness, the function has no global and no constant above 127 behind the three places. Measured again: 5 in front of memset (a size that is a local or parameter times a number: mov, shl or imul, push), 33 between the constructor of rect and &lt;&lt;=, 10 between += and the first >>; both larger places hold no call, so they are stores that are dead in the release, and many sums of 14 (a point copied from a reference), 12 (a point copied), 9 (a member plus a number), 7 fit; untried: a first value of area.bottom_right (row + 1, column + 1: 23 bytes)

## town_window

- **tried** `t_town_window::creature_double_click(t_creature_array_window *, int)`<br>town_window.cpp; 0x12c bytes, there 0x17a; 10 calls, there 15; ?; unchanged in: 2.2<br>read 2026-12-26 for the count of register loads: it agrees with the note. The two copies of the new dialog take eax and ecx, so an argument loaded for run_modal comes in edx (a global bool: 7 bytes, 5 more, not the 4), and behind run_modal every register is a forced ecx, so nothing later can tell. The frame of 2002 has the 6 dwords of ours (the first call at 0x3f in both), so no local came in; a small number and a loaded local or parameter as two arguments (2 + 4 for our 2) keep the 4 bytes; untried: none
- **tried** `t_town_window::trigger_temporary_army_events()`<br>town_window.cpp; 0x15a bytes, there 0x164; 19 calls; ?; clue: param; unchanged in: offsets in 1.0, 2.2<br>tried 2026-12-26: seven forms with the long continue (the increment of the loop lies more than 127 bytes in front, so a continue here has 5 bytes, not 2): if (i->second.get() != 0) { if (i->second->empty()) continue; i->second->trigger_events(); } has 5 of the 10 bytes and every other distance; a second continue behind the call or in an else lands behind the call, a test of a constant in between is 6 too long, && true 1 short. The count of register loads has no witness: behind empty() every register is the forced ecx of a call. So 5 bytes without a call and without a place in the frame are still missing behind the continue; a bool of the window beyond 0x80 set there (10) would stay in the release; untried: none
- **ideas** `t_town_window::build_all()`<br>town_window.cpp; 0x27e bytes, there 0x20c; 33 calls, there 27; ?; unchanged in: 2.2<br>read 2026-12-26: the count of register loads has no witness behind update_nobility_display(): no instruction there changes its length with the register. Two facts more. (1) The program of July 2002 (build_all ends at 0x82702f) has the text of Complete: the loop with break and fade_in, both window updates, and nothing behind update_nobility_display. So the text of 2002 (while loop without fade_in, one window update, two calls more) is no older state of the release source but a text of the debug build alone, most likely a second body under #ifdef _DEBUG, which would stand in Complete too and leave nothing. (2) The frame of 2002 has the 7 dwords of the trial and no esi (the first call stands at 0x3c with both), so the 5 bytes behind the second call are code: a long jump, a comparison of the answer with a small number and a short jump, or the answer stored in a global (mov [x], eax or al: 5 bytes), which no reading had so far; untried: which two functions; a block under #ifdef _DEBUG can go into the source only with them

## adventure_ai

- **tried** `t_adventure_ai::do_turn(t_adventure_frame *)`<br>adventure_ai.cpp; 0x5f4 bytes, there 0x5fd; 62 calls, there 61; frame, ?, registers; unchanged in: -<br>read 2026-12-26, looking for a named constant: our sources have no constant that is false and asked in an if, the map of 2002 lists no static data (only functions), and the program of July 2002 calls start_turn directly behind the flush, as Complete does, so the constant was false there too. The count of register loads adds one condition: at the text of the second log 2002 is one load behind ours, so its first block loads 4, 7 or 1 registers where our four calls and the test load 5. The 13 bytes in front of the first and the fifth call fit, besides the forms of the comment, a test of the constant and a bool stored in a global (7) with a plain function, which nobody has compiled; untried: none that the sizes can decide
- **tried** `t_adventure_ai::calculate_value_of_location(const t_adv_map_point &)`<br>adventure_ai.cpp; 0x21c bytes, there 0x213; 15 calls; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>read 2026-12-26: one question of the note is answered. The program of January 2003, the release of the branch of the debug build, has this function at 0x475b60 to 0x475d69 with the end of Complete: the cost is loaded and its upper half stored in front of the multiplication by k_value_scale. So the branch of 2002 had no text of its own: one text gives 9 bytes less without optimization and this order with it, unless the compiler of that program (the one with the processor pack) orders otherwise. The count of register loads has no witness, the 9 bytes lie behind the last call among instructions of the floating point unit. Measured here: the single return is 97.95 in Complete, the multiplication stands in front of the load, as in the first return of the same function, which is one expression and has that order in Complete too; untried: none

## adventure_path_finder

- **tried** `find_enemy(t_adventure_map &, const t_adventure_enemy_marker &, t_adv_map_point, const t_creature_array &, t_direction *)`<br>adventure_path_finder.cpp; 0x216 bytes, there 0x26a; 14 calls, there 20; ?, frame, registers; clue: constant, param; unchanged in: -<br>tried 2026-12-25: compiled with get_direction_offset() and assert(army.X() == marker.get_army()->X()), X an unnamed member function without arguments: the assert, the ramp, the step and the four calls at the end are equal, the && from there. Left: 10 bytes of the prologue (more locals), 4 before is_ramp_open, 36 after the step, where 2002 does not ask for the data again, and three calls (15 35 22) between the first and the last iterator. Read 2026-12-26: the 4 before is_ramp_open are no statement: the jump out of the while is the near one (6 for 2), since the body is longer than 127 bytes with the 36. The program of January 2003 (0x4e9a50) has the body of Complete but for get_direction_offset(direction) in the place of the table: nothing of the 36 bytes and of the three calls is left in a release, so they are assertions or values that nobody reads. The order of the inline functions in the debug object says the same as the assert found: get_army() const of the marker is first needed here; untried: none
- **tried** `t_adventure_path_finder::check_water(t_path_step &)`<br>adventure_path_finder.cpp; 0x467 bytes, there 0x468; 21 calls, there 22; ?, registers; unchanged in: -<br>read 2026-12-26 with the count of register loads: no place of 1 byte, so the count is the same as ours or has no witness. Two facts. (1) The two places are one: 19 bytes in front of each virtual call. The 4 more of the second (23) are its jump over the block of is_boat, which is long in 2002 because the block grew past 127 bytes, and short here. (2) The program of January 2003, of the branch of the debug build, has the code of Complete at 0x4ea560: the trigger is stored in the step, loaded from there once, and is_actor is called through it, and it calls get_direction_offset() for each direction. So the 19 bytes leave nothing in a release of the same branch. Counted: all four mentions of the trigger through step.trigger with its test give 27 more, the answer kept as a pointer to the virtual base 16 (3 short); the 2 bytes less behind the first call are a jump of an else that 2002 does not have; untried: none

## map_renderer

- **tried** `t_map_renderer::t_impl::on_terrain_changed_helper(const t_vector_set<t_map_point_2d> &, const std::map<int, int> &, const std::map<int, int> &, t_clip_list &)`<br>map_renderer.cpp; 0x260 bytes, there 0x2ea; 24 calls, there 30; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: the editors of 1.0 and 2.2 have the code of Complete here, so no program shows the five calls of 2002 between the height of the column and the clip list (distances 20, 6, 27, 67 and 58 or 61); untried: none
- **tried** `t_map_renderer::subtile_hit_test(const t_screen_point &, t_map_point_2d &) const`<br>map_renderer.cpp; 0x260 bytes, there 0x293; 18 calls, there 19; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-25: open, only the editor calls it: 2002 has one assertion more, behind y. Compiled with assert(y >= 0 && y &lt; k_adventure_tile_height - level_top_y * 2): all 19 calls, the one distance in front of the assertion 5 bytes short, so its condition is another one (28 bytes, three comparisons or a longer one); within the bounds tile_top_y and tile_bottom_y it is 11 or 12 short; untried: none

## windows_game

- **tried** `WinMain(HINSTANCE, HINSTANCE, LPSTR, int)`<br>windows_game.cpp; 0x343 bytes, there 0x48c; 47 calls, there 58; ?, registers, frame, signature; clue: constant, param; unchanged in: 2.2<br>tried 2026-12-25: compiled with the list of the arguments in the debug form: these 30 calls equal; the mutex and the version are Complete's; left: three strings and a local of more than 100 bytes, two calls behind create_window, the use of both parts of each argument (two calls) and a call in front of DirectDrawCreateEx, not known; untried: none
- **ideas** `set_resolution(int, int, bool, bool)`<br>windows_game.cpp; 0x39d bytes, there 0x3a5; 22 calls, there 23; ?, registers; unchanged in: 1.0, 2.2<br>read 2026-12-26 by the order of the inline functions in the debug object: windows_game has every inline function of 2002 in the order of 2002 and none is missing, so the unknown call at +53 is no inline function that this unit needs first: a function with a body in a source file, or an inline one that an earlier function of the unit has used already; untried: the functions without arguments that window_handler and WinMain call in front of it

## adv_blacksmith

- **tried** `t_adv_blacksmith::create_items_list()`<br>adv_blacksmith.cpp; 0x51d bytes, there 0x44a; 52 calls, there 43; other parameters in 2002; frame, ?, registers; unchanged in: 2.2<br>tried 2026-12-25: compiled with arrays of t_artifact_type for the three arrays of artifacts and with one class: 40 of 43 distances equal. Left: 36 bytes and one call between the test at the start and get_allowed_artifacts (38, 20, 25 there; 29, 18 here), not known; Complete has nothing there; untried: none

## adventure_events_mover

- **tried** `t_adventure_event_mover::preprocess_path(const t_adventure_path &, t_level_map_point_2d)`<br>adventure_events_mover.cpp; 0xec bytes, there 0xf7; 6 calls; frame, ?; clue: local; unchanged in: - (no address in Complete)<br>tried 2026-12-26 again, decoded first: the same answer, 3 bytes for the local and 5 + 3 for a load into EAX from a variable outside and the store; the headers of the unit declare no such int but k_tile_size, which has no sense here; untried: none

## adventure_frame

- **ideas** `t_adventure_frame::replay_turn()`<br>adventure_frame.cpp; 0x316 bytes, there 0x26b; 33 calls, there 29; ?, registers, frame, signature; unchanged in: 2.2<br>tried 2026-12-26: compiled without the test of can_act, with select_town(0) of one argument, and with a function without arguments of m_map behind attach_replay_adventure_map(): the first 18 calls of 2002 at their distances (the 7 bytes at the head are the flag of the temporary text, no local). Left: the 10 calls behind it, 0x16 0x11 0xa 0x1c 0x28 0x23 0x19 7 0xc 0xf and the end at 0x15. The jump of the test of m_replay_map is short, so they stand outside its block, or the block is the failure and ends with a return (then 0x16 is its jump of 5 and 12 bytes in front of the next call); the last two are destructors of two locals that live to the end; 0xa fits operator new for an object of 128 bytes or more; untried: t_adventure_event_playback of 2002 (list of events, attach, set_player_turn, start, none of them virtual) as these calls

## adventure_sounds

- **ideas** `handle_adventure_sound_minimization(bool)`<br>adventure_sounds.cpp; 0x2a9 bytes, there 0x2b1; 28 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: four forms more that store minimized in a second static or in was_minimized behind the loop: 9 bytes for the 8, none exact; untried: which global goes into an unread local

## army

- **tried** `t_army::execute_script(t_army_scriptable_event, t_army *)`<br>army.cpp; 0x39e bytes, there 0x3b0; 43 calls; frame, signature; clue: param; unchanged in: -<br>tried 2026-12-26: the +12 is the virtual execute of 2002 (its __chkesp stands there, so all 43 calls agree) and Complete has changed it. The +6 is the frame alone: 28 to 36 bytes more above this, or 40 below it, that no code of 2002 touches; the context and all of its constructors have the size of ours. Contexts, pointers and unused locals are compiled; an unused array of 32 characters would fit as well as others, so what it was cannot be told

## army_mover

- **tried** `t_army_mover::enter_new_square()`<br>army_mover.cpp; 0x546 bytes, there 0x822; 42 calls, there 69; ?, frame, registers; unchanged in: 2.2<br>tried 2026-12-26: with a second assertion (m_steps_left > 0 or another int against 0), a third point without a value behind start and end, the steps written out as in the 1.1 of July 2002 (0x532cc0) and t_level_map_point_2d const& position in front of them, which update_active_sounds gets: 69 calls, all distances but two of 3 bytes: difference lies far in the frame there, though all named locals together take 0x74 bytes. (end - start) * m_scale without the local is wrong (the factor is loaded too early), t_screen_point const& difference has the first 3 bytes and then 3 too many; all of them are exact in Complete. Changed by Complete: play_walking_sound

## attackable_obstacle

- **tried** `t_attackable_obstacle::place(t_battlefield &, const t_map_point_2d &)`<br>attackable_obstacle.cpp; 0x1a2 bytes, there 0x1b7; 17 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 57 forms more, the quotient or the rest in a local of six types with % 2, & 1 and % 2u: the nearest is 6 bytes off (short); the signed % 2 has the 9 bytes but never Complete's code; untried: none

## battlefield

- **ideas** `t_battlefield::get_placement_points(const t_map_point_2d &, t_combat_creature &, int)`<br>battlefield.cpp; 0x2e7 bytes, there 0x2e8; 32 calls; ?; unchanged in: offsets in 1.0, 2.2<br>tried 2026-12-26: 240 forms of the last loop (for, while, for without a condition; eight texts of the comparison; the answer of erase put into current, place or nothing; place++ and ++place; braces): the flag of the returned list stays in EAX, 1 byte short. The registers go round in the order of their use, so 2002 used one or two more, or fewer, somewhere behind the last answer of a call and in code of the same length; untried: the first loop with the same length and another number of registers

## bink_wrapper

- **ideas** `t_bink_wrapper::write(std::streambuf &) const`<br>bink_wrapper.cpp; 0x10e bytes, there 0x257; 11 calls, there 13; ?; clue: constant; unchanged in: - (no address in Complete)<br>tried 2026-12-26: read by the lengths, nothing compiled: the calls at 90 and 96 are c_str() and fopen(c_str(), "rb") (6 bytes apart), those at e3 and f2 fseek(file, 0, SEEK_END) and ftell(file), and file lies beyond 0x80 (15 bytes from one to the other, 12 if near), so a buffer lies on the stack. The call at c2 has 14 bytes of arguments, as a function that gets the stream and m_resource_name. Not known: the first call with 45 bytes in front of it and 52 behind, and what stands from 133 on; untried: a head with memset or a put of a version, and a loop with fread and sputn over the buffer

## combat_path_finder

- **tried** `t_combat_path_finder::generate_paths()`<br>combat_path_finder.cpp; 0x856 bytes, there 0x856; 31 calls; ?, registers; unchanged in: -<br>tried 2026-12-26: with get_direction_offset(direction) for the table, a cost of 16 bits, and attack_distance and is_in_attack_reach set before the cost in both parts for an attack 3 bytes are left between the test of is_obstacle and the second push; table, 32 bits and order are those of Complete. 34 forms of that part: a local for the old cost (int +0, unsigned short 10 longer, short 1), one for the new cost (6 to 7 longer), the comparison turned or as a difference (2 bytes), == true at a bit (1 byte each), a chained assignment into cost or blocked_cost (5 to 6 longer), nested tests, + 0, 1 + 1: none. The part behind it stays equal only if the number of registers used up there does not change (mod 3), so the 3 bytes are one more operation on a register with a small number, or its store. 1.1 has old.cost > movement and (direction & 1) + 2 twice, as Complete; old_data.cost >= movement + 1 is equal, but nothing speaks for that text; untried: none

## combat_spell_single_target

- **tried** `-::t_town_gate::begin_casting()`<br>combat_spell_single_target.cpp; 0x424 bytes, there 0x3fc; 43 calls, there 45; signature, ?, registers, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: not compiled in 2002's form; left: behind the end of the first test 2002 has other calls (1c f 21 f 8 11, then begin_spell at 25) where Complete reads t_combat_escape_data; f and 21 fit a pointer that is tested for 0 and a virtual function of it; the four texts stand behind three tests (25 9, 1e 9, 19 9, c 9) and not in a switch, and ok_dialog has one argument less (-2 twice); its battlefield has find_nearest_town(bool, bool &, bool &) const, which Complete has not and which may be one of the calls, not proven; untried: none

## creature_bank

- **tried** `t_creature_bank::set_reward()`<br>creature_bank.cpp; 0x265 bytes, there 0x264; 14 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: all changes of one statement: none nearer; untried: none

## creature_info_window

- **tried** `t_creature_info_window::t_creature_info_window(const t_screen_point &, const t_creature_array *, t_skill_mastery, t_layout, t_window *)`<br>creature_info_window.cpp; 0xb9f bytes, there 0xbae; 106 calls, there 108; ?, registers; unchanged in: 1.0, 2.2<br>tried 2026-12-26: all calls and all distances of 2002 but one byte (0xbad, there 0xbae: or al, 1 for or ecx, 1 at the portrait, a register) with four differences: an unused point at the top in place of portrait_position, t_screen_point portrait_position(0, 0) in front of ring_point and no zeros in front of the loop, ring = 0, and an unused point behind it in the loop. 1.0 to Complete have the zeros at the top and in front of the loop, so 2002 stood on a branch of its own; the form gives 90 in Complete. The register wants two loads more (or one less) of the same length anywhere between m_ring_bitmaps and the portrait; the guess ring = 0 has 10 bytes and no load, and ring = ring_images[0][i] there gives the register, but is 6 bytes too long. Eleven other spellings of the loops, the tables, the points and the reference: the register stays; untried: none

## dialog_file

- **ideas** `t_dialog_file::create_buttons(t_window *, t_screen_point)`<br>dialog_file.cpp; 0x1031 bytes, there 0xf9a; 146 calls, there 138; ?, frame, registers; clue: param; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of position and layer with the second point in the form

## dialog_garrison

- **tried** `t_dialog_garrison::create_garrison_window()`<br>dialog_garrison.cpp; 0x141f bytes, there 0x1385; 178 calls, there 175; ?, registers, signature; unchanged in: -<br>2026-12-26: the number of names in front decides whether the block for a foreign garrison stands behind the return, as in Complete, or in front of it; no expansion turns. Measured on 2e684694c: both compilers want any number but 0, 5 and 61 more, modulo 64. The missing name was t_creature_array_window::set_disabled, which 2002 has

## draw_terrain

- **ideas** `enumerate_tile_points_within_screen_rect(t_map, int, const t_screen_rect &, const t_screen_point &, t_func)`<br>draw_terrain.h; 0x3c3 bytes, there 0x3e0; 21 calls; ?, frame; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 25 forms. 1.1 (0x31b460) has the code of Complete, so one text gave both. Equal to 2002 between the constructor of row_point and get_screen_point is only row_point.column written directly, the product in front of + x, then row_point.row (54 bytes; also with row_point.row in place of row_sum); that is exact in the battlefield window, but in the four functions of the map renderer sub and mov change places (99.31). In front of the constructor 13 bytes are missing: the ternary has to stay (each if gives 95), so a local for it (6) and a constant such as half the width of a tile (7), or the sums split in two (4 and 6); each of them leaves Complete at 99.31. Untried: size, x and y beyond 0x80 (3 bytes for each mention), with sema frame made to take templates

## fireball

- **tried** `-::t_fireball_releaser::compute_origin(const t_map_point_3d &, const t_map_point_3d &) const`<br>fireball.cpp; 0x155 bytes, there 0x15c; 12 calls; ?, frame; unchanged in: 2.2<br>tried 2026-12-26: the 4 bytes in front of sum += step are the long jump over the loop, so only the 3 in front of cell >> 4 are open. Compiled without a change of length: the assignment of cell inside the call, by a cast to t_map_point_2d, by its two members, a t_map_point_2d around the shift; cell = point = ... is 22 shorter; a frame of 0x5c has no place beyond 0x80; untried: none

## font

- **tried** `t_font::wrap_text(t_string_vector &, const char *, int) const`<br>font.cpp; 0x41e bytes, there 0x423; 43 calls; frame, registers; clue: param; unchanged in: 1.0, 2.2<br>found, not put in: int new_width = line_width beside gap, new_width += gap + word_width, if (new_width &lt;= width) line_width = new_width is equal to 2002; the release differs in two instructions there with both compilers (it keeps the sum in gap, as 1.0 of March 2002 does), so no text is known that gives both

## game_window

- **ideas** `t_window::open(const t_screen_rect &, t_window *)`<br>game_window.cpp; 0xc8 bytes, there 0xe6; 8 calls, there 9; frame, ?; clue: constant; unchanged in: 1.0, 2.2<br>tried 2026-12-26 again, decoded first: the branch is the question, 12 bytes of arguments, a call, 3 bytes, a jump of 2, and one more local of 4 bytes. if (!(!is_open() \|\| (_assert(text, file, line), 0))) return; in 11 spellings: the first distance fits, the second is 6 or more too long, for the 0 is tested. An _assert in an if with an empty else, or with return, has both; untried: a debug macro of the project with a local of its own

## gateway_base

- **tried** `t_gateway_base::teleport_army(const t_gateway_base &, t_army *, t_adventure_frame *, bool, const std::string &, t_handler_1<t_army *>)`<br>gateway_base.cpp; 0x1176 bytes, there 0x10b2; 199 calls, there 191; frame, signature, ?; unchanged in: 2.2<br>not looked at 2026-12-25 in the round for the forms of 2002; untried: none

## mage_guild_window

- **ideas** `t_mage_guild_window::create_spell_icons()`<br>mage_guild_window.cpp; 0x10a3 bytes, there 0x109a; 151 calls; frame, ?; unchanged in: -<br>tried 2026-12-26: read by the lengths: where layer is 0, 2002 does not call get_type() but a function with three constants and without a test (20 bytes; assert(false) and assert(0) have 26, _assert("...", __FILE__, __LINE__) fits), with layer near; then the message takes the name, k_town_keyword of a near local (alignment) and k_town_keyword of a far one: that is town_type, the first local, which nothing else reads. In the source now, exact. By the frame layer lies within 0x80, spell_background_rect and town_type beyond (other names). Left: 29 bytes from the last ~string to the next call and 37 from there to the string for frame: behind get_rect there is no room for the copy of a rectangle (8 bytes in place of 23), and 9 bytes more in front of it; untried: rect made anew in the loop, an increment in front of it

## main_menu

- **tried** `t_main_menu::net_join(const std::string &, const t_network_address &, const std::string &)`<br>main_menu.cpp; 0x65c bytes, there 0x4b2; 87 calls, there 53; other parameters in 2002; ?, registers, signature; unchanged in: 2.2<br>tried 2026-12-26: written after the 1.1 of July 2002 (0x708b80): the session as in net_host with start_join, two dialogs new t_basic_dialog(this) with title, text and cancel button, the answer in one int, m_message_dialog = 0 behind the first, net_drop("Join Abandoned") at the end: 52 of 53 calls at their distances. Left: between the last run_modal and net_drop 2002 has 33 bytes, a call on a member of the menu with an answer that is tested (as if (m_session) would be) and 10 to 15 bytes in front of it that 1.1 does not have. The function is Complete's own by now

## player

- **tried** `t_player::write(std::streambuf &) const`<br>player.cpp; 0x2ca bytes, there 0x1ee; 23 calls, there 17; ?, class, registers; unchanged in: 2.2<br>tried 2026-12-26: 15 forms more of the loops and the first two statements on the text without the part of Complete: i in each loop, unsigned, short or unsigned char, ++i, i += 1, i != k, a while loop, *(m_keys + i), the version in a local, the cast in the argument, the name with a return: none moves the register; untried: none

## random_town

- **ideas** `t_random_town::preplacement(t_adventure_map &, int)`<br>random_town.cpp; 0x332 bytes, there 0x34d; 33 calls, there 34; ?, registers; unchanged in: 2.2<br>tried 2026-12-26, read as a sentence: between get_link_alignment() and the next call 14 bytes for the test of 12, behind that call 2 more, so perhaps one jmp of 2 bytes in each (a question of its own for each of the two values); behind get_alignment() 15 bytes of arguments, a call that is not in the release, 3 bytes of cleaning up and the store of its answer in m_type (9), or no cleaning up and m_type from a local (12). The program of July 2002 and the one of January 2003 read the member of the player and store it, no trace of the call; read from the bytes, nothing compiled this time; untried: a cdecl function of 2002 with a town type as its answer

## simulated_combat

- **tried** `t_simulated_combat::choose_action(t_simulated_combat_creature &)`<br>simulated_combat.cpp; 0x32e bytes, there 0x332; 34 calls; frame, registers; unchanged in: 2.2<br>tried 2026-12-26: 40 forms of the last three statements, four texts for the first flag beside those of before. With int can_shoot = 0 the 3 bytes in front of the first can_shoot() are there (exact with SP5, too), then 3 are missing behind it and 6 behind the second get_range_effect (a name for its answer has them); with a bool all fits but 3 bytes at each can_shoot = false. can_shoot = ... >= range_effect has 2 of the last 3 but is not exact; if/else, ?: and && are too long. 1.1 and January 2003 have the code of Complete there; untried: none

## sorted_clip_list

- **ideas** `quadnode_intersect_with_rect(t_quadtree_node &, t_screen_rect &)`<br>sorted_clip_list.cpp; 0x41 bytes, there 0xb1; 0 calls, there 3; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: compiled with a stand-in class whose constructor takes a point by value, one object from the first 8 bytes of node and one from those of rect, then four comparisons: both calls have the 13 bytes of 2002 (the struct read through the pointer, 10, and the address of the local, 3), which a function with two numbers as arguments does not have (16). Left: the prologue of 2002 is the one with rep stosd (0x16), so the frame has 10 dwords or more where the two objects of 8 bytes give 4; and 98 bytes of comparisons stand behind the calls where four of locals and members give 44. Complete has the function only expanded, four times in insert_rect_into_tree, as our four comparisons of the members and nothing else, so the two calls are inline and leave nothing; untried: two objects of 16 bytes or more that are made from a point each, and eight comparisons

## stationary_combat_object

- **ideas** `t_stationary_combat_object::place_during_read(t_battlefield &)`<br>stationary_combat_object.cpp; 0x8c bytes, there 0xcc; 7 calls, there 11; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: read by the bytes once more, nothing compiled. The prologue is 1 byte shorter than ours of three dwords, so the frame has five and EDI is saved; then the end has 11 bytes and not 13 behind the last of the four calls: 2 bytes are left there, and an assertion would leave the 3 of its add esp. So the last call takes its arguments off by itself, and the four calls are no assertion. The second has 11 bytes in front, 9 of them the length of m_compound_object, the third 2, the length of mov ecx, eax; untried: a function of the compound object in a second branch, with a jump of 2 bytes in front of the first and the last

## summon_obstacle

- **tried** `-::t_summon_smoke::impact(t_counted_ptr<t_combat_creature>, t_map_point_2d)`<br>summon_obstacle.cpp; 0x50f bytes, there 0x515; 56 calls; frame; unchanged in: 2.2<br>tried 2026-12-26: every distance but the two uses of the temporary cached pointer is equal, so the four bytes more in the frame are a local that is not even set: a copy of a parameter would cost six bytes somewhere. With such an int or bool the size is that of 2002 and the code of Complete another one; untried: none

## town_list_window

- **tried** `t_town_list_window::update()`<br>town_list_window.cpp; 0x45c bytes, there 0x47a; 49 calls; ?, frame; unchanged in: offsets in 1.0, offsets in 1.1, offsets in 2.2<br>tried 2026-12-26: read once more. The 3 bytes behind the constructor of position are not count = 0 beyond 0x80: all other uses of count are equal, so it lies near. They are as long as the result of a call kept in a local (mov [ebp-n], eax), which the constructor does not have. An unread int = m_selected - m_first_visible in front gives the 27 bytes, and both programs stay as they are; nothing gives the 3, and nothing names the first; untried: none

## Explained

The debug build has a call, a block or a version of its own that the releases before and after it do not have, or a word that no program shows. We know the length and the place, not what it said, so it is not in our source.

- `t_academy::ai_value(const t_adventure_ai &, const t_creature_array &, int) const` (academy): a form of the debug build's branch alone; 1.0, 1.1, January 2003 and Complete pass the 1000. Compiled with hero->get_experience_needed_for_next_level() for the experience and the variable unused: equal; the reference to the stack and the nested condition come from there
- `t_adv_move_booster::ai_value(const t_adventure_ai &, const t_creature_array &, int) const` (adv_move_booster): another formula, though 1.1 of July 2002 has Complete's code: 13 forms with days as a float or an int behind ai_value() and both factors in the last line are equal to 2002, none of them is exact in 1.1; the factors are the same ones, so apart from rounding the value is the same
- `t_adventure_event_set_owner::t_adventure_event_set_owner(t_army *, int)` (adventure_events_set_owner): compiled with one bool member set in front of m_object_id: equal to 2002 (0xca, 4 calls). Nobody calls the constructor in Complete, so which member it was has no witness and it is not in the source
- `t_adventure_frame::t_adventure_frame(t_adventure_map *, t_window *)` (adventure_frame): compiled 2026-12-26 in the form of 2002 as a class of its own behind the source, with stand-ins for what is not known: the size (0x651) and all 74 calls at their distances. What 2002 has: (1) three base classes with a table of virtual functions, the third with a destructor (the callback of the session, by the destructor of 2002); (2) 37 members with a constructor, all with a destructor; the 19th takes a parameter (m_session(session), the member of t_counted_thread_safe_ptr&lt;t_network_session> that the order of the inline functions shows behind the mini map), the 20th an allocator (a list), the 25th a small constant; (3) the body begins with one call that has 5 bytes in front and nothing behind: a member function of the frame, the map, the parent or the session with one small constant, or one of a global object without arguments; which, is not known; (4) then m_team_view and m_map, and the text of Complete without m_cheat_menu_removed, m_shroud_turned_on, m_full_update_needed, m_in_combat, m_updates_held, m_update_needed and the whole block of the network; (5) in front of m_path_finder = 0 three stores of 36 bytes: one bool and two numbers, or three pointers; (6) behind the hourglass one bool and a function of the frame without arguments, or a number and a plain function; then move_memory_window_to_front; (7) the animated window of the sample cursor is kept in a local of 4 bytes that nothing reads: that makes the 13 bytes and the frame larger than 0x80, which the prologue of 2002 has. (7) stands in the source of Complete now, exact with both compilers; the rest is what Complete changed (another network layer) or names an unknown function. Unknown calls: (3) and the function of (6)
- `t_adventure_map::set_current_player(int)` (adventure_map): compiled with one more question in the condition (0x11 bytes, a call without arguments that returns a bool): equal, 6 calls; by its length it is asked of player or of this. Which one cannot be told; 2.2 has the code of Complete
- `t_adventure_path_finder::search_to(const t_adv_map_point *, unsigned int, t_handler_2<const t_adventure_path_point &, bool &>)` (adventure_path_finder): compiled 2026-12-26 with other words in the three places that were left: equal to 2002, the size and every call. (1) The condition of the trigger has one test of 12 bytes and one of 11: with m_path_type != k_path_search_wandering and step.to.move_cost &lt;= limit (a far local against a near parameter) it is equal, in either order; a global bool has 12 here (no eax), and the bools that nothing reads do not fit. So Complete changed this condition, or 2002 compares something else of this shape; which, the sizes do not say. (2) The two assertions: their tests have 12 and 8 bytes and load one register together, counted by the instructions behind them that are a byte longer or shorter with another register (check_water, get_terrain, the operator of the map, push). The test of 8 bytes always loads one, so the test of 12 loads none: it is no bool of the frame and no member behind the pointer data (one load each, compiled: the places behind move), and no bit behind a near pointer (two). It compares values of the frame with numbers: two near ones against a small number, joined (destination == 0 \|\| limit == 0 is equal, so is destination against destination_data), or one far number against a large one (step.from.adjusted_move_cost &lt; 1000000 is equal). The test of 8 is two near values against each other or the first member behind a near pointer. The words in the source stay the guess they were (15 and 17 bytes): no natural sentence of 8 bytes was found, so nothing is changed there. Not known: what the assertions say and what the 11 bytes compare
- `ai_value_of_bless_spell(const t_hero *, t_spell, const t_creature_array *)` (ai_value): 2002 has four case blocks more with values that stand elsewhere too (two in front of the health boost, one behind it, one in front of vampiric touch); with divine aura, divine protection, holy armor and stoneskin apart it is equal, but Complete's blocks then stand in another order: Complete's grouping is the present one; compiled so: equal
- `t_artifact_value_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect &)` (ai_value): (25 December, see below: the version of 2002 is compiled and equal) exact in Complete; 99.99 against the Chinese edition (87.48 before), left there: the destructor call at +0x3f5 leads to ~set and with us to ~_Tree. 1.0 and 1.1 have the code of Complete: const sets, iterators without a value in the declaration; the debug build has another version of the function. As it was before (sets not const, iterators with their value) compiled without Complete's silence in the last case (2002 has one more local set to a constant beside best, and behind the loop adds hero->ai_value() times one factor to m_value): equal; whether the factor is a constant, or best times that local, the bytes do not tell; July 2002 has the present form; untried: none
- `t_army_dialog_garrison::get_artifact_pile_position(t_adv_map_point &, t_counted_ptr<t_adv_artifact_pile> &)` (army_dialog_garrison): compiled with an assertion in front of the question for the army whose test has 8 bytes (position.row == position.column was the trial): equal to 2002; the test's words have no witness, so it is not in the source
- `get_icon(t_artifact_type)` (artifact_properties): compiled with a second test of the type against a number of one byte behind is_cut (type != k_artifact_none was the trial): equal to 2002; Complete is not exact with it, and which number it was no program shows
- `t_basic_dialog::add_display_window(t_window *, const std::string &)` (basic_dialog): compiled with the width from the length of the caption, if (length > 20) width = 160; else width = 80; and 160 in the call: equal to 2002 (0x1e7, 21 calls), and exact in Complete. The three numbers are a guess, so the statement stands in a comment
- `t_score_dialog::initialize()` (dialog_score): a form of the debug build's branch alone: compiled with get_screen_rect() for m_parent->get_screen_rect(), twice: equal, 44 calls; Complete: 92. 1.0, 1.1 and 2.2 ask the parent as Complete does
- `get_outcome_text(t_creature_array &)` (estimate_outcome): 2002 calls one function of the frame more, whose answer nobody reads, between the frame and attacker = get_selected_creatures(); compiled with get_selected_army() there: equal, 23 calls. The releases before and after do not have the call, so it belongs to the debug build; any function without arguments has its length
- `-::t_cloud_of_confusion::ai_weight(const t_combat_creature &) const` (fireball): compiled with a second constant to multiply the result with: equal to 2002; Complete has only the one, and the value of the other has no witness
- `t_game_application::update_cursor(t_window *, const t_screen_point &)` (game_application): 2002 asks one global more beside window != 0; compiled with a global pointer there: equal, 33 calls. 1.0, 1.1, January 2003 and Complete do not have the question, so it belongs to the debug build; which global is not known
- `t_hero::get_sound(t_adv_actor_action_id)` (hero): tried 2026-12-26: if (m_bonuses[...] == 0) return sound.get(); return t_creature_stack::get_sound(action);, or the other way round: equal. Within one byte of the start a hero has only the bonuses, the two lists of bonuses with an end and m_raw_adventure_movement_left, a float, which would be longer; so it asks a bonus, and which one no length says. The 1.0, the 1.1 and Complete have the single return, so it is their change
- `-::wrap_draw_helper(t_abstract_bitmap<unsigned short> &, t_screen_point, const t_source &, t_screen_point, t_screen_point, t_func)` (map_renderer): a form of the debug build's branch alone; 1.0, 1.1 and Complete have the formula of positive_modulo. Compiled with x %= width; if (x &lt; 0) x += width; for both coordinates, and with size.y copied into a local that the outer loop counts down (6 bytes): equal, 15 calls
- `t_recruit_dialog::add_cost_icons(const std::string &, t_window_list &, std::vector<t_text_window *> &, const std::string &)` (recruit_dialog): equal to 2002, compiled 26 December (0x8f2, 84 calls) with the names that stand here now, if point is centred in icon_rects[count - 1 - place] and moved by material_rect.left and .top; [place + 3 - count] and an empty text_rect in place of material_rect have the same length, so only the shape is certain: count is read there, and the corner is not that of the icon. In Complete it is icon_rects[place] throughout (84 with the form of 2002, 98.43 with a reference), and 1.0 to 2.2 have that, too
- `t_magi_hut::visit_next_eye(t_tile_visibility)` (shroud_removers): another version of the function, though 1.1 of July 2002 has Complete's code: k_eye_range is a constant of the function in 2002 (put in); there it returns false first if the team is negative, in one block with the rest: equal with that, 40 calls; 1.1 and Complete refuse the early return, and a second return false at the end of the block, too
- `t_town_prison_window::scrollbar_move(t_scrollbar *, int)` (town_prison_window): the debug build's branch lacks the line that moves the selection; 1.1, January 2003, 2.2 and Complete have it. Compiled without it: equal

## Doubt: called a change of Complete, but 1.1 has the code

In 12 of the 1,199 functions that Complete changed by their notes, the program of July 2002 has Complete's code to the byte. So the release did not change. Either the difference leaves no trace in a release, as an assertion or a test that the call makes itself, or the branch of 2002 changed the function and Complete does not descend from that, or the form is ours to find.

- `t_adventure_event_update::write(std::streambuf &)` (adventure_events_update): m_has_new_model is Complete's, else equal to 2002; compiled so: equal
- `t_saved_combat::get_battlefield()` (adventure_map): changed: as in 2002, only the member's place differs
- `t_army_mover::activate_trigger()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_enemy_army_attack::activate_trigger()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal; the angle is a local
- `t_enemy_army_attack::on_end()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_combat_path_finder_base::get_path(t_map_point_2d, t_combat_path &)` (combat_path_finder_base): compiled without the 32 bits of the cost: equal
- `set_pixel_masks(unsigned short, unsigned short, unsigned short)` (convert_16_bit): changed: 2002 sets variables here that no release sets (g_inverse_green_16_bit_mask_shifted and the two shifts lie in the .bss of all of them and nobody writes them). The nearest text of 2002 of 3,672 compiled ones: g_inverse_green_16_bit_mask_shifted = ~g_green_16_bit_mask_shifted, then g_num_red_green_forward_shift = the sum of two counts, g_num_reg_green_backward_shift = the third, and both shifts of the last mask by the first of them: the distances from the first count on are 0x14, 0x19, 0x3a where 2002 has 0x14, 0x18, 0x3a, and 0x4d in front for 0x4c; 8 bytes at the start are open
- `read_traits()` (creature_traits): compiled without the members enabled and expansion of t_creature_traits, their two assignments and the two loops behind the table: equal; these two members are also the 36 bytes more of operator=. set_creature_dwellings, set_portraits and set_abilities are in 2002, too
- `t_metatile_map::t_impl::t_impl(const t_abstract_tile_map &, long)` (metatile_map): changed: 0x2d6 bytes and all 14 calls equal (2026-12-26) with int first_row = row * k_tiles_per_metatile; for (int i = 0; i &lt; k_tiles_per_metatile; i++) { int tile_row = first_row + i; ... }, so without the question tile_row &lt; tile_row_count. 1.0, 1.1 and Complete ask it; of the forms with it none has the length of 2002. Without it a map whose height is no multiple of 4 asks for rows behind its end; whether the game had such a map was not looked up
- `t_new_map_line::~t_new_map_line()` (new_map_dialog): made by the compiler; Complete's code proves the members of the class
- `draw_scan_line(const t_bitmap_layer_24 &, int, t_int_pixel *, int, int)` (scale_bitmap): compiled 2026-12-26: equal to 2002 (0x34b bytes, all 10 calls) with a copy of the row behind the first return (t_bitmap_row line = *row, read for the offset in all three places), the constructor of color behind alpha_ptr, alpha in front of alpha_depth, one unread int set to 0 behind it, 19 bytes in front of dest_weight (three unread int: two copies and a 0; or a bool for alpha_depth == 4 with remaining in front of dest_weight), an assertion of one local with 0 behind alpha_weight on a line beyond 127, and continue; at the end of the loop. Complete is exact with every piece but the copy: with it 96.14. An int offset in its place is exact and 5 bytes short of 2002; 432 spellings of x, right and the first return give no 5 bytes. 1.0 has no trace of the copy either. In the source is the assertion
- `-::clamp_to_map(int, const t_screen_point &, t_map_point_2d &)` (transition_calculator): tried 2026-12-26: equal and exact in two ways, both without a reason: the last sum without a name and the 1 of the last line with one; the 1 with a name and the distance written out; untried: none

## Made by the compiler

Destructors, copies and `=` have no text. A member or a base that Complete has more, or fewer, changes them; the reason goes into `config/reviews/debug_map.tsv`, cause `calls` or `size`.

| Function | Unit | Calls | There | Bytes | There |
| --- | --- | ---: | ---: | ---: | ---: |
| `t_hero::t_hero(t_hero const &)` | hero | 17 | 15 | 1306 | 1264 |
| `t_hero_carryover_data::t_hero_carryover_data(t_hero_carryover_data const &)` | carryover_data | 6 | 6 | 499 | 496 |
| `t_map_header::operator=(t_map_header const &)` | campaign_file_header | 8 | 8 | 507 | 480 |
| `t_script_artifact_action::t_script_artifact_action()` | script_artifact_action | 3 | 3 | 104 | 128 |
