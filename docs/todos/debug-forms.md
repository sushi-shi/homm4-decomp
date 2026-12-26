<!-- Written by `homm4 sema open --write-readme`; do not edit. -->
# Forms of 2002

The debug build of 28 October 2002 survives as a linker map: the size of each function and the places of its calls. A function of ours that differs there has a form that the developers did not write, or Complete changed it. This page is the memory of that work: what is left, and what was compiled already with which result, so that nobody compiles the same form again. [How to read the map and which forms worked](../matching/README.md#forms-of-2002).

The notes come from the ledger, `config/inlines/read/FILE.tsv`. Write one with `homm4 sema inlines --read --again --note 'tried DATE: the forms, with what each gave; untried: the next idea' FUNCTION`, and this page again with the command above. `homm4 sema open UNIT` shows one unit with its objects as they are.

| Functions that 2002 has too | |
| --- | ---: |
| equal to 2002: the size and every call | 10,367 |
| changed by Complete, or in the branch of 2002 alone: compiled so it was equal, or the difference is accounted for | 1,155 |
| open: looked at, with an idea that nobody compiled | 42 |
| open: never looked at | 1 |
| open: tried out, no idea left | 91 |
| of those that Complete changed, 1.1 of July 2002 has the code to the byte: [doubt](#doubt-called-a-change-of-complete-but-11-has-the-code) | 14 |
| of all these, with other parameters or another result in 2002: 79 equal, 246 changed by Complete, 21 open (0 never looked at) | 346 |
| made by the compiler for a class that differs, [no reason written](#made-by-the-compiler) | 4 |
| initializers of variables that differ, most often tables with other entries; not looked at one by one | 3 |
| of 2002, not in our source, and not explained | 6 |

All debug objects were made from the sources as they are.

"Unchanged in" names the older programs that have the code of our text. The source of the debug build is that of the 1.x versions. So a function that stands in 1.0 of March or in 1.1 of July 2002 has not changed, and its difference is ours to find. If only 2.2 of October 2002 has it, the add-on can have changed it. "offsets": the same instructions, but a class has grown. "perhaps": the same code, but so short that it can be another function. "no address": Complete has no code of its own for it.

A clue is a length that had one cause wherever somebody found it; `homm4 sema open --clue NAME` lists its functions:

| Clue | What to try first | Open functions |
| --- | --- | ---: |
| param | 10 bytes more, or 6 with a short jump, in a condition: one more `&& param != 0`. The release drops it where the function has returned for it | 11 |
| nesting | 1 byte at the first condition that differs. Fewer: the body stands inside the condition (`je` over it, 6 bytes). More: the test ends in return or continue (`jne` and `jmp`, 7 bytes) | 0 |
| local | 3 bytes in front of the first call: one local more or fewer, often one variable for two loops | 6 |
| rows | 7 bytes more where a loop begins: `offset.column = 0;` in front of `for (offset.column = 0; ...)` | 0 |
| constant | 7 bytes more elsewhere: `int const k_x = N;` in the function | 14 |
| players | two calls more of 7 bytes at get_player(i): `*m_map->get_players()[i]` | 0 |
| assertion | one call more and 26 to 33 bytes: an assertion. 26 or 29 for a local or `false`, 28 or 31 for the first member of a parameter, 29 or 32 for another member; the higher number is a line above 127 | 4 |
| listener | the base t_adventure_frame_listener, only in Complete, and something else besides | 1 |

| Unit | Equal | Changed by Complete | Open | Ideas | Never | Tried |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [adventure_frame](#adventure_frame) | 78 | 51 | 13 | 9 | 0 | 4 |
| [battlefield](#battlefield) | 203 | 62 | 8 | 5 | 0 | 3 |
| [adventure_ai](#adventure_ai) | 136 | 26 | 4 | 0 | 0 | 4 |
| [adventure_path_finder](#adventure_path_finder) | 30 | 0 | 4 | 2 | 0 | 2 |
| [combat_window](#combat_window) | 42 | 35 | 4 | 2 | 0 | 2 |
| [windows_game](#windows_game) | 60 | 4 | 4 | 1 | 0 | 3 |
| [town_window](#town_window) | 70 | 30 | 3 | 0 | 0 | 3 |
| [adv_altar](#adv_altar) | 10 | 0 | 2 | 0 | 0 | 2 |
| [adventure_enemy_marker](#adventure_enemy_marker) | 14 | 1 | 2 | 1 | 0 | 1 |
| [army](#army) | 95 | 11 | 2 | 0 | 0 | 2 |
| [artifact_properties](#artifact_properties) | 11 | 1 | 2 | 0 | 0 | 2 |
| [attack](#attack) | 15 | 2 | 2 | 0 | 0 | 2 |
| [bink_wrapper](#bink_wrapper) | 17 | 0 | 2 | 1 | 0 | 1 |
| [chain_lightning](#chain_lightning) | 9 | 0 | 2 | 1 | 0 | 1 |
| [combat_ai](#combat_ai) | 8 | 9 | 2 | 2 | 0 | 0 |
| [combat_creature](#combat_creature) | 239 | 23 | 2 | 0 | 0 | 2 |
| [dialog_caravan_creation](#dialog_caravan_creation) | 17 | 13 | 2 | 1 | 0 | 1 |
| [fireball](#fireball) | 54 | 3 | 2 | 0 | 0 | 2 |
| [map_renderer](#map_renderer) | 205 | 12 | 2 | 0 | 0 | 2 |
| [player](#player) | 81 | 25 | 2 | 0 | 0 | 2 |
| [report_combat_results](#report_combat_results) | 8 | 8 | 2 | 0 | 0 | 2 |
| [saved_combat](#saved_combat) | 14 | 7 | 2 | 0 | 0 | 2 |
| [sound](#sound) | 39 | 4 | 2 | 0 | 0 | 2 |
| [spellbook_window](#spellbook_window) | 48 | 3 | 2 | 0 | 0 | 2 |
| [summoning_spell](#summoning_spell) | 8 | 2 | 2 | 0 | 0 | 2 |
| [town_prison_window](#town_prison_window) | 4 | 2 | 2 | 1 | 0 | 1 |
| [adv_blacksmith](#adv_blacksmith) | 1 | 2 | 1 | 0 | 0 | 1 |
| [adv_object_model](#adv_object_model) | 43 | 0 | 1 | 0 | 0 | 1 |
| [adventure_events_mover](#adventure_events_mover) | 9 | 0 | 1 | 0 | 0 | 1 |
| [adventure_events_set_owner](#adventure_events_set_owner) | 7 | 0 | 1 | 0 | 0 | 1 |
| [adventure_map](#adventure_map) | 259 | 52 | 1 | 0 | 0 | 1 |
| [adventure_sounds](#adventure_sounds) | 16 | 0 | 1 | 1 | 0 | 0 |
| [ai_combat_data_cache](#ai_combat_data_cache) | 31 | 10 | 1 | 0 | 0 | 1 |
| [army_dialog_garrison](#army_dialog_garrison) | 1 | 1 | 1 | 0 | 0 | 1 |
| [army_mover](#army_mover) | 21 | 12 | 1 | 0 | 0 | 1 |
| [attackable_obstacle](#attackable_obstacle) | 13 | 0 | 1 | 0 | 0 | 1 |
| [basic_dialog](#basic_dialog) | 52 | 2 | 1 | 0 | 0 | 1 |
| [beastmaster_hut](#beastmaster_hut) | 13 | 0 | 1 | 0 | 0 | 1 |
| [bitmap_group_window](#bitmap_group_window) | 9 | 0 | 1 | 1 | 0 | 0 |
| [carryover_data](#carryover_data) | 20 | 6 | 1 | 0 | 0 | 1 |
| [castle_gate](#castle_gate) | 21 | 0 | 1 | 0 | 0 | 1 |
| [combat_ai_melee_action](#combat_ai_melee_action) | 20 | 5 | 1 | 1 | 0 | 0 |
| [combat_path_finder](#combat_path_finder) | 6 | 1 | 1 | 0 | 0 | 1 |
| [combat_spell_single_target](#combat_spell_single_target) | 221 | 3 | 1 | 0 | 0 | 1 |
| [compressed_filter](#compressed_filter) | 23 | 1 | 1 | 0 | 0 | 1 |
| [convert_16_bit](#convert_16_bit) | 14 | 0 | 1 | 0 | 0 | 1 |
| [creature_bank](#creature_bank) | 19 | 3 | 1 | 0 | 0 | 1 |
| [creature_info_window](#creature_info_window) | 14 | 1 | 1 | 1 | 0 | 0 |
| [default_artifacts](#default_artifacts) | 80 | 1 | 1 | 0 | 0 | 1 |
| [dialog_file](#dialog_file) | 14 | 4 | 1 | 1 | 0 | 0 |
| [dialog_garrison](#dialog_garrison) | 9 | 4 | 1 | 0 | 0 | 1 |
| [dialog_teleporter_entrance](#dialog_teleporter_entrance) | 14 | 3 | 1 | 0 | 0 | 1 |
| [draw_terrain](#draw_terrain) | 20 | 0 | 1 | 1 | 0 | 0 |
| [estimate_outcome](#estimate_outcome) | 1 | 1 | 1 | 0 | 0 | 1 |
| [external_string](#external_string) | 6 | 0 | 1 | 0 | 1 | 0 |
| [font](#font) | 16 | 1 | 1 | 0 | 0 | 1 |
| [game_application](#game_application) | 12 | 2 | 1 | 0 | 0 | 1 |
| [game_window](#game_window) | 127 | 1 | 1 | 0 | 0 | 1 |
| [gateway_base](#gateway_base) | 10 | 0 | 1 | 0 | 0 | 1 |
| [get_artifact_damage_modifier](#get_artifact_damage_modifier) | 72 | 0 | 1 | 0 | 0 | 1 |
| [linkage_data](#linkage_data) | 5 | 0 | 1 | 0 | 0 | 1 |
| [mage_guild_window](#mage_guild_window) | 19 | 2 | 1 | 1 | 0 | 0 |
| [main_menu](#main_menu) | 28 | 29 | 1 | 0 | 0 | 1 |
| [memory_buffer](#memory_buffer) | 25 | 0 | 1 | 0 | 0 | 1 |
| [metatile_map](#metatile_map) | 34 | 0 | 1 | 0 | 0 | 1 |
| [ownable_garrisonable_adv_object](#ownable_garrisonable_adv_object) | 447 | 9 | 1 | 0 | 0 | 1 |
| [play_combat_animation](#play_combat_animation) | 2 | 1 | 1 | 1 | 0 | 0 |
| [quest_site](#quest_site) | 45 | 8 | 1 | 1 | 0 | 0 |
| [random_town](#random_town) | 3 | 0 | 1 | 0 | 0 | 1 |
| [run_combat](#run_combat) | 1 | 1 | 1 | 0 | 0 | 1 |
| [sanctuary](#sanctuary) | 23 | 4 | 1 | 0 | 0 | 1 |
| [scale_bitmap](#scale_bitmap) | 5 | 0 | 1 | 0 | 0 | 1 |
| [script_change_owner](#script_change_owner) | 9 | 0 | 1 | 1 | 0 | 0 |
| [script_targeting](#script_targeting) | 9 | 0 | 1 | 1 | 0 | 0 |
| [simple_dialog](#simple_dialog) | 2 | 4 | 1 | 0 | 0 | 1 |
| [simulated_combat](#simulated_combat) | 58 | 6 | 1 | 1 | 0 | 0 |
| [sorted_clip_list](#sorted_clip_list) | 27 | 2 | 1 | 1 | 0 | 0 |
| [split_creatures_dialog](#split_creatures_dialog) | 3 | 1 | 1 | 0 | 0 | 1 |
| [stationary_combat_object](#stationary_combat_object) | 29 | 7 | 1 | 1 | 0 | 0 |
| [summon_obstacle](#summon_obstacle) | 13 | 1 | 1 | 1 | 0 | 0 |
| [town_list_window](#town_list_window) | 18 | 0 | 1 | 1 | 0 | 0 |
| [turn_duration_timer](#turn_duration_timer) | 0 | 1 | 1 | 0 | 0 | 1 |

## Functions that we lack

- `bitset<188>::operator[](unsigned int) const` in adv_shrine: every function of the file has the size and the calls of 2002, so the map does not tell which place needed it
- `t_counted_ptr<t_caravan>::get() const` in adventure_ai: one of the places that hand a caravan on as a pointer says get(), the others leave the conversion to the compiler; the same code and the same length, so the map does not tell which
- `t_random_number_generator::t_random_number_generator(long)` in adventure_map: the place that had it is not known
- `t_artifact_set::t_artifact_set(bitset<232> const &)` in adventure_map: the place that had it is not known
- `t_abstract_function_1<void, t_adventure_event_base *>::t_abstract_function_1<void, t_adventure_event_base *>()` in adventure_map: the place that had it is not known
- `t_counted_const_ptr<t_combat_creature>::operator*() const` in combat_creature: the variable or member of this type is not known

## adventure_frame

- **tried** `t_adventure_frame::do_end_turn(bool)`<br>adventure_frame.cpp; 0x489 bytes, there 0x219; 60 calls, there 43; other parameters in 2002; ?, signature, class, frame; unchanged in: 2.2<br>tried 2026-12-25: compiled as one loop for all players: end of the turn, both selections cleared, update, next player; a computer plays and saves, a human gets the view, the turn and the saved game: all 43 calls at the same places, the function 2 bytes longer behind the last one; network, replay, timer and the test for retiring are Complete's; untried: none
- **tried** `t_adventure_frame::menu_click(int)`<br>adventure_frame.cpp; 0x6ae bytes, there 0x5db; 76 calls, there 69; frame, class, ?, registers, signature, class and frame; unchanged in: -<br>read again 26 December: is_network as a local is proven by both compilers, which refuse the call in the condition; untried: none
- **tried** `t_adventure_frame::dig()`<br>adventure_frame.cpp; 0x796 bytes, there 0x694; 100 calls, there 89; ?, frame; unchanged in: -<br>exact with Service Pack 5. With the compiler of the Chinese edition it depends on the number of names in front of the function, as choose_next_month_creature does (docs/todos/leads.md has the numbers)
- **tried** `t_adventure_frame::key_up(t_key_event)`<br>adventure_frame.cpp; 0xb3 bytes, there 0xb5; 5 calls; ?; unchanged in: -<br>tried 2026-12-26: all changes of one statement and their joins: none nearer. 2002 has 2 bytes more, a short jump, behind move_selected_army; untried: none
- **ideas** `t_adventure_frame::evaluate_victory_condition()`<br>adventure_frame.cpp; 0xe29 bytes, there 0x92e; 186 calls, there 126; signature, ?; unchanged in: 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: a variable beside them that nothing reads, for the place that 2002 has there
- **ideas** `t_adventure_frame::set_resolution(int)`<br>adventure_frame.cpp; 0x26f7 bytes, there 0x254d; 402 calls, there 369; frame, class, ?, registers, signature; unchanged in: -<br>tried 2026-12-25: not compiled in the form of 2002: read by order of the calls only. The scroll window for the day, the timer, the handler of the army window and the last loop over the windows are of Complete; 2002 fetches the bitmaps with two calls instead of three for each of the three sizes and copies the icons in a loop of its own at the beginning. untried: the function without the four parts of Complete, then the bitmaps through a bitmap cache of one call
- **ideas** `t_adventure_frame::key_down(t_key_event)`<br>adventure_frame.cpp; 0xef3 bytes, there 0xaf1; 179 calls, there 142; ?, signature, frame, registers; unchanged in: 2.2<br>tried 2026-12-25: without the chat and the replay 142 calls each. Left: at the head 10 bytes less in front of the first call and 9 more behind it (2002 tests a flag and calls a function with a truth value there; its name is not known); 2 bytes at select_town are its second argument, and the test for a network game at the cheats is of Complete. untried: the candidates for that function with a truth value (show_all and the like)
- **ideas** `t_adventure_frame::net_async_drop_player(unsigned long)`<br>adventure_frame.cpp; 0xb5 bytes, there 0x273; 7 calls, there 34; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-25: not compiled in the form of 2002: 34 calls, 7 of ours; it looks for the player through the session and tells the others in a message of its own. untried: the loop over the players with *m_map->get_players()[i], which gives the 15 7 7 of the distances there
- **ideas** `t_adventure_frame::t_adventure_frame(t_adventure_map *, t_window *)`<br>adventure_frame.cpp; 0x7dd bytes, there 0x651; 94 calls, there 74; other parameters in 2002; frame, ?, registers; clue: local; unchanged in: 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: the 5 bytes as a plain function without arguments (a call and nothing else), the 16 as a session that is kept like in the main menu
- **ideas** `t_adventure_frame::replay_turn()`<br>adventure_frame.cpp; 0x316 bytes, there 0x26b; 33 calls, there 29; ?, registers, frame, signature; unchanged in: 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: one test for replaying and a playback at its head, as replay_turn_finish has it in 2002
- **ideas** `t_adventure_frame::net_send_full_update(unsigned long, bool)`<br>adventure_frame.cpp; 0x35e bytes, there 0x3aa; 38 calls; other parameters in 2002; frame, ?, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: not compiled in the form of 2002, which sends the map with its own message structure (with its size) through the session; read by order of the calls only. untried: the send functions of main_menu in their form of 2002 (the session is known there) as a model
- **ideas** `t_adventure_frame::net_map_replace(t_counted_ptr<t_network_message>)`<br>adventure_frame.cpp; 0x25e bytes, there 0x1f7; 37 calls, there 26; other parameters in 2002; ?, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: not compiled in the form of 2002, which reads the map from its own message structure and knows no session change here; read by order of the calls only. untried: read_network_game with a pointer and a length, as main_menu has it in 2002
- **ideas** `t_adventure_frame::net_drop(const char *)`<br>adventure_frame.cpp; 0x105 bytes, there 0x103; 12 calls; signature, ?, frame; unchanged in: 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: the calls of 2002 named by their lengths first, then the places in the frame

## battlefield

- **tried** `t_battlefield::choose_action()`<br>battlefield.cpp; 0x3aa bytes, there 0x2e0; 41 calls, there 32; ?, registers; unchanged in: offsets in 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: none
- **tried** `t_battlefield::raw_cell_hit_test(const t_point_2d<t_rational<int> > &, t_map_point_2d &) const`<br>battlefield.cpp; 0x522 bytes, there 0x523; 52 calls; ?; unchanged in: 2.2<br>tried 2026-12-26: 480 forms (four conditions, five ways to turn is_left, 24 orders of the last statements): none equal. Nearest: if (is_left == true), is_left = !is_left behind the distance, the orders 0213 and 0231, 1 byte too long in front of the end; untried: none
- **tried** `t_battlefield::get_placement_points(const t_map_point_2d &, t_combat_creature &, int)`<br>battlefield.cpp; 0x2e7 bytes, there 0x2e8; 32 calls; ?; unchanged in: offsets in 1.0, 2.2<br>tried 2026-12-26: all changes of one statement and their joins: none nearer; untried: none
- **ideas** `t_battlefield::t_battlefield(t_combat_context &, const t_screen_point &, t_battlefield_terrain_map &, t_combat_window *, const std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > &, bool, const t_combat_escape_data *, int)`<br>battlefield.cpp; 0x6b3 bytes, there 0x8cd; 76 calls, there 102; other parameters in 2002; ?, frame, registers, signature; clue: assertion; unchanged in: offsets in 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: the text of 2002 for the part that Complete rewrote
- **ideas** `t_battlefield::end_combat()`<br>battlefield.cpp; 0x72f bytes, there 0x591; 88 calls, there 74; ?, class, frame, signature, registers; unchanged in: offsets in 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: a name of another length for i or the armies
- **ideas** `t_battlefield::t_battlefield(t_creature_array *, t_creature_array *, const t_combat_escape_data &, int)`<br>battlefield.cpp; 0x468 bytes, there 0x3ee; 56 calls, there 50; other parameters in 2002; ?, signature; unchanged in: offsets in 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: the text of 2002 for the part that Complete rewrote
- **ideas** `t_battlefield::get_breath_targets(const t_combat_creature &, const t_attackable_object &, const t_map_point_2d &, const t_map_point_2d &, bool) const`<br>battlefield.cpp; 0x505 bytes, there 0x4be; 47 calls, there 46; frame, ?, registers; unchanged in: -<br>tried 2026-12-26: the question for Sanctuary is Complete's; without it 3 bytes are left in front of sign_of: the temporary point for its result lies deeper in the frame than that of get_footprint_center. No name of a local (210 renamed) and no unread int bring that; untried: another order of the statements that make temporaries
- **ideas** `t_battlefield::add_damage_text(const t_combat_creature &, int, int)`<br>battlefield.cpp; 0x486 bytes, there 0x48d; 45 calls; ?; clue: constant; unchanged in: offsets in 1.0, offsets in 2.2<br>tried 2026-12-26: one statement of 7 bytes behind the first text window: size.x = 0 or size.y = 0 there is equal and exact with SP5, but the code gives no reason for it, so it is left out; an int const there moves two places of the frame, a pointer to the window is 1 byte too long; untried: which local it is, no program shows it

## adventure_ai

- **tried** `t_adventure_ai::do_turn(t_adventure_frame *)`<br>adventure_ai.cpp; 0x5f4 bytes, there 0x5fd; 62 calls, there 61; frame, ?, registers; unchanged in: -<br>tried 2026-12-26: exact with a flagged lever, the content of the block is open. The comment in the source has the forms: of 1,794 measured, sets with all five places exist, the fourth (2d) as a function of Windows with several arguments or a virtual function of m_map, whose last call is __chkesp. They cost 72 to 74 tuples at least, the upper end of what fits, and the map names none of the five calls, so the sizes alone do not decide; untried: none
- **tried** `t_adventure_ai::calculate_threat()`<br>adventure_ai.cpp; 0x6ba bytes, there 0x6d9; 69 calls, there 71; ?; unchanged in: offsets in 1.0, 2.2<br>tried 2026-12-26: the bytes at the start fit two readings: a getter of what a member points to, its answer kept near, and a getter of that answer, kept near as well (both unread); or f(constant, m_x->a()) with a function of C in the debug build alone. 2002 has no function of C with such parameters that the release drops, and for the first there are many pairs of the right length, for example of m_player: they cannot be told apart by length. Everything behind it agrees
- **tried** `t_ai_army_builder::merge_with_existing_data(const t_creature_stack &)`<br>adventure_ai.cpp; 0x1f5 bytes, there 0x204; 22 calls; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: the 15 bytes stand in front of the first call, change no other distance and are no assertion: numbers that nothing reads. An int = 0 and two bools = false fit, so does a copy of a member with a copy of the parameter, and others; all old releases have our code. Which it was cannot be told
- **tried** `t_adventure_ai::calculate_value_of_location(const t_adv_map_point &)`<br>adventure_ai.cpp; 0x21c bytes, there 0x213; 15 calls; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: return value * k_value_scale / data.move_cost in place of the last three statements: equal, but not exact in Complete, which loads the cost before the multiplication. 45 forms of that length, with other orders of the factors, a double for the loss or the total danger, casts of the parts and turned sides, are equal in 2002 and none is exact. Which text gives both is not known, all that we had is tried

## adventure_path_finder

- **tried** `find_enemy(t_adventure_map &, const t_adventure_enemy_marker &, t_adv_map_point, const t_creature_array &, t_direction *)`<br>adventure_path_finder.cpp; 0x216 bytes, there 0x26a; 14 calls, there 20; ?, frame, registers; clue: constant, param; unchanged in: -<br>tried 2026-12-25: compiled with get_direction_offset() and assert(army.X() == marker.get_army()->X()), X an unnamed member function without arguments: the assert, the ramp, the step and the four calls at the end are equal, the && from there. Left: 10 bytes of the prologue (more locals), 4 before is_ramp_open, 36 after the step, where 2002 does not ask for the data again, and three calls (15 35 22) between the first and the last iterator; untried: none
- **tried** `t_adventure_path_finder::check_water(t_path_step &)`<br>adventure_path_finder.cpp; 0x467 bytes, there 0x468; 21 calls, there 22; ?, registers; unchanged in: -<br>tried 2026-12-25: compiled with get_direction_offset() for the table kept in a static pointer (the Chinese edition is exact with it): all 22 calls, 19 distances equal. Left: 19 and 23 bytes between check_trigger and the virtual call, 2 less after the first. With the answer of check_trigger kept as t_adv_object_map_info const* 3 and 7 are left there, so the pointer was probably of a base class; a cast at the call gives 9, the empty trigger asked first 27; 1.0 and 1.x have the code of Complete; untried: none
- **ideas** `t_adventure_path_finder::search_to(const t_adv_map_point *, unsigned int, t_handler_2<const t_adventure_path_point &, bool &>)`<br>adventure_path_finder.cpp; 0xdd9 bytes, there 0xdc7; 78 calls; frame, ?, registers; unchanged in: -<br>read 2026-12-25: all calls equal; in 2002 beyond_limit lies beyond 0x80 and destination_data within it (other names or order of the locals); +2 and -2 around push() and three times -1 are open; untried: every form
- **ideas** `t_adventure_path_finder::push(t_path_step &)`<br>adventure_path_finder.cpp; 0x3bc bytes, there 0x3be; 14 calls; frame, registers; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 263 forms of the second assertion (get_data, get_existing_data, m_path_map.get, get_trigger_object, the tests of the map and comparisons, each with six points): assert(m_path_map.get(step.to, true).X == step.to.X) with a member within 0x80 has the 31 bytes behind the call and 51 of the 53 in front (X is move_cost, adjusted_move_cost, state or enemy, any comparison), so 2002 pushes 2 bytes more, as long as one more constant argument, or a local instead of the constant; get_existing_data(step.to) is 5 short, a pointer compared with step.trigger or step.tile has the 31 behind it, too. untried: a function that takes the point and two constants and gives a reference or a pointer

## combat_window

- **tried** `get_alternate_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: 1.0, 2.2<br>tried 2026-12-26: 20 bytes in front of memset, the same in get_alternate_texture and get_preferred_texture, everything behind it equal; the frame has more than 8 dwords either way, so locals add nothing to the prologue. 20 is two stores of a number (7 each) and a pointer to the array (6), or a store, a size computed from it (5) and 8 more; no released program has a trace; untried: none
- **tried** `get_preferred_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: 20 bytes in front of memset, the same in get_alternate_texture and get_preferred_texture, everything behind it equal; the frame has more than 8 dwords either way, so locals add nothing to the prologue. 20 is two stores of a number (7 each) and a pointer to the array (6), or a store, a size computed from it (5) and 8 more; no released program has a trace; untried: none
- **ideas** `t_combat_window::t_combat_window(t_combat_context *, t_window *, const t_combat_escape_data *, int)`<br>combat_window.cpp; 0x2b7 bytes, there 0x183; 32 calls, there 17; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: the text of 2002 for the part that Complete rewrote
- **ideas** `get_terrain_weights(const t_adventure_map &, int *, const t_level_map_point_2d &, const t_map_point_2d &)`<br>combat_window.cpp; 0x23c bytes, there 0x26c; 21 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: read as a sentence, nothing compiled that fits. Missing: 5 bytes in front of memset, the length of a size that is a local or a parameter times 4 (mov, shl, push) and not of a constant; behind the three constructors, whose 21 bytes of shift, cell_size and cell_mask agree, 33 bytes in front of &lt;&lt;=; 10 in front of the first >>. No call more, and no released program has a trace, so they are dead stores or tests that the optimizer drops; untried: a first value of area.bottom_right (row + 1, column + 1: 23 bytes)

## windows_game

- **tried** `WinMain(HINSTANCE, HINSTANCE, LPSTR, int)`<br>windows_game.cpp; 0x343 bytes, there 0x48c; 47 calls, there 58; ?, registers, frame, signature; clue: constant, param; unchanged in: 2.2<br>tried 2026-12-25: compiled with the list of the arguments in the debug form: these 30 calls equal; the mutex and the version are Complete's; left: three strings and a local of more than 100 bytes, two calls behind create_window, the use of both parts of each argument (two calls) and a call in front of DirectDrawCreateEx, not known; untried: none
- **tried** `window_handler(HWND, UINT, WPARAM, LPARAM)`<br>windows_game.cpp; 0x89b bytes, there 0x8a9; 57 calls; ?, registers; unchanged in: 2.2<br>tried 2026-12-25: 2002 hands g_full_screen to set_resolution where the game becomes active in a window and where the display changes, and has a break behind the released keys. Complete has false at both places: with g_full_screen at one of them it is exact, but the program made with the first compiler falls from equal to 89.9; with both: 91; with the break: 86, it has lost it. Compiled with all three, 3 bytes stay behind the last invalidate(), as if one register more or less were used up to there; untried: none
- **tried** `paint_windows()`<br>windows_game.cpp; 0x36f bytes, there 0x377; 23 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 1.0, 1.1 and Complete have one code. Left: 8 bytes behind the second Restore that use no register and no more of the frame than one dword (two bool locals have the 8 bytes, but then a temporary of the subtraction lies beyond 0x80, 3 bytes too many); an empty else if leaves no code; untried: none
- **ideas** `create_back_buffer()`<br>windows_game.cpp; 0x1c8 bytes, there 0x1d0; 12 calls; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: a message in the branch of the window gives all 12 calls. Its arguments are 8 bytes and as many registers short: with g_full_screen as the first argument, or with two locals more, 8 bytes are there and one load behind the message is 1 shorter, so 2002 loads 4, 7 or 1 registers for the message; int top = rect.top gives 4. All of these are EXACT; the text is ours. 8 bytes without a register are missing in paint_windows, too, behind a call of the system as here; untried: a macro that both use behind a call

## town_window

- **tried** `t_town_window::build_all()`<br>town_window.cpp; 0x27e bytes, there 0x20c; 33 calls, there 27; ?; unchanged in: 2.2<br>tried 2026-12-26: Complete changed the front (can_act()), the loop (while (true) with fade_in for each building) and the update of the list, and ok_dialog has one parameter more. Compiled without them, with while (i &lt; count) { if (can_build(i)) create_building(i); enum_incr(i); } and if (m_town_list != 0): all distances equal, and the frame too, so ESI is not saved and no virtual function is called. Behind update_nobility_display() 2002 has two calls more: 15 bytes in front of the first, 9 in front of the second, 5 behind it. No release has them, and their bytes fit too many readings
- **tried** `t_town_window::creature_double_click(t_creature_array_window *, int)`<br>town_window.cpp; 0x12c bytes, there 0x17a; 10 calls, there 15; ?; unchanged in: 2.2<br>tried 2026-12-26: read again: 6 bytes of arguments in place of the 2 of push 0 (a global bool in al would have them, but dl stands there, 7), or a call with two arguments, one of them a local; of the functions of t_window and the army dialogs in the map of 2002 only run_modal(bool), close(bool), set_visible(bool) fit the class, none has two such parameters. 4 bytes alone are a bool local with a constant, whose place is missing in the prologue, or a second state of the handler, which would change the other states too; no text found; untried: none
- **tried** `t_town_window::trigger_temporary_army_events()`<br>town_window.cpp; 0x15a bytes, there 0x164; 19 calls; ?; clue: param; unchanged in: offsets in 1.0, 2.2<br>tried 2026-12-26: 30 forms more of the test on empty() and of continue: the 10 bytes lie behind empty() in every reading; && true gives 9 of them, == TRUE and one more test of this 6, a cast to int and one continue 5, != true 1, ?: 11, none 10. Read as arguments of the last call (they are pushed before the army is asked for): a member at 0x80 or more fits (3 + 6 + 1), but the map of 2002 has no function of t_army, t_actor or t_adventure_object with such a parameter alone; untried: none

## adv_altar

- **tried** `t_adv_altar::select_skill_for_computer(t_army &)`<br>adv_altar.cpp; 0x2ab bytes, there 0x2d5; 21 calls, there 22; signature, ?; unchanged in: 2.2<br>tried 2026-12-26: 470 compiled changes: only the assertion known before comes nearer
- **tried** `t_adv_altar::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>adv_altar.cpp; 0x68a bytes, there 0x678; 73 calls; ?, signature; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: nothing beyond the note

## adventure_enemy_marker

- **tried** `t_adventure_enemy_marker::find_blocked_directions(const t_adventure_path_point &, const t_creature_array &, bool, t_adv_map_point *, bool *, bool *)`<br>adventure_enemy_marker.cpp; 0x216 bytes, there 0x212; 11 calls; ?; unchanged in: -<br>tried 2026-12-26: 405 compiled changes, also assertions at each statement: nothing nearer than 133 of 155
- **ideas** `t_adventure_enemy_marker::mark_enemy(const t_army *, const t_adventure_path_finder_enemy_data_view &, t_skill_mastery)`<br>adventure_enemy_marker.cpp; 0xb32 bytes, there 0xac8; 45 calls, there 46; frame, ?, registers; unchanged in: -<br>not looked at again 2026-12-25; untried: the calls of 2002 beside ours place by place, to find the one call more

## army

- **tried** `t_army::execute_script(t_army_scriptable_event, t_army *)`<br>army.cpp; 0x39e bytes, there 0x3b0; 43 calls; frame, signature; clue: param; unchanged in: -<br>tried 2026-12-26: the +12 is the virtual execute of 2002 (its __chkesp stands there, so all 43 calls agree) and Complete has changed it. The +6 is the frame alone: 28 to 36 bytes more above this, or 40 below it, that no code of 2002 touches; the context and all of its constructors have the size of ours. Contexts, pointers and unused locals are compiled; an unused array of 32 characters would fit as well as others, so what it was cannot be told
- **tried** `t_army::trigger_event(t_army &)`<br>army.cpp; 0xf4 bytes, there 0xf7; 9 calls; constant; clue: local; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all that differs is one local of 4 bytes with a constant (7 bytes) in front of the first test, nothing reads it: int const k = 1 and t_player* owner = 0 are both equal and exact. The place is the same for each name, so what it was cannot be told

## artifact_properties

- **tried** `get_potion_effect(t_artifact_type)`<br>artifact_properties.cpp; 0x22c bytes, there 0x240; 3 calls; ?; unchanged in: 2.2<br>tried 25 December by the search tool: 23 bytes more in 2002; two changes together fill them and are exact in Complete: the test of s_effects_ready in a bool that is compared with true, or the number of the potions in an int first and the result in a local. None is proven, so none is put in; one potion more in the table (+20) fits, too
- **tried** `get_icon(t_artifact_type)`<br>artifact_properties.cpp; 0x33a bytes, there 0x340; 34 calls; signature; clue: param; unchanged in: 2.2<br>tried 2026-12-26: 86 compiled changes: is_cut(type) kept in a bool leaves 1 byte, && type != k_artifact_none is equal; which second question 2002 asks is not known

## attack

- **tried** `t_attack::resolve()`<br>attack.cpp; 0x1195 bytes, there 0x1069; 159 calls, there 139; ?, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: -20 calls and 261 bytes are Complete's five rolls with the ids of both creatures, the other 39 are 13 locals that lie nearer to EBP for want of the ids (3 bytes each); compiled: the 139 calls agree, left 3 differences, all multiples of 3, places in the frame; untried: none
- **tried** `t_attack::check_random_curse()`<br>attack.cpp; 0x2c1 bytes, there 0x29e; 27 calls, there 23; ?; unchanged in: offsets in 2.2<br>tried 2026-12-25: the random number with the ids of both creatures is Complete's; compiled with random(count): all 23 calls, left +6, -3 and -3, places in the frame; untried: none

## bink_wrapper

- **tried** `t_bink_wrapper::open_bink_stream(bool, int, bool, int)`<br>bink_wrapper.cpp; 0x37b bytes, there 0x382; 35 calls; ?; clue: constant; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: one local of 4 bytes with a constant behind next_frame(), which nothing reads, is equal to 2002 and exact in 1.1 and Complete; its name is not known. m_is_new_frame = true there is exact, too, but one byte longer than 2002, since the next load takes another register; every other member with true or false, in front of the call and behind it, is not exact; untried: none
- **ideas** `t_bink_wrapper::write(std::streambuf &) const`<br>bink_wrapper.cpp; 0x10e bytes, there 0x257; 11 calls, there 13; ?; clue: constant; unchanged in: - (no address in Complete)<br>tried 2026-12-26: read by the lengths, nothing compiled: the calls at 90 and 96 are c_str() and fopen(c_str(), "rb") (6 bytes apart), those at e3 and f2 fseek(file, 0, SEEK_END) and ftell(file), and file lies beyond 0x80 (15 bytes from one to the other, 12 if near), so a buffer lies on the stack. The call at c2 has 14 bytes of arguments, as a function that gets the stream and m_resource_name. Not known: the first call with 45 bytes in front of it and 52 behind, and what stands from 133 on; untried: a head with memset or a put of a version, and a loop with fread and sputn over the buffer

## chain_lightning

- **tried** `-::t_chain_bolt::get_next_target()`<br>chain_lightning.cpp; 0x331 bytes, there 0x304; 47 calls, there 42; ?; unchanged in: offsets in 2.2<br>equal to 2002 (0x304, 42 calls), compiled with random(targets.size()) for the generator of the battlefield: empty() for the question, the iterator declared behind the roll, and a loop over all with if (index-- &lt;= 0) break; read from the distances alone (d b b c 15 c 9 25). index-- == 0 has the same length and is not exact in Complete
- **ideas** `t_chain_lightning::cast_on(t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>, int, bool)`<br>chain_lightning.cpp; 0x2b8 bytes, there 0x2bb; 30 calls; frame; unchanged in: 2.2<br>tried 2026-12-26: the 3 bytes lie between operator-> and __chkesp of the virtual call of get_total_hits, so a place of the frame; 363 other names of one local, none; July 2002 has the code of Complete; untried: names of two locals at once

## combat_ai

- **ideas** `ai_check_retreat(t_battlefield &)`<br>combat_ai.cpp; 0x326 bytes, there 0x475; 43 calls, there 55; ?, registers, frame; clue: constant; unchanged in: offsets in 2.2<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: the text of 2002 for the part that Complete rewrote
- **ideas** `suggest_retreat(t_battlefield &, bool)`<br>combat_ai.cpp; 0x35f bytes, there 0x3cb; 42 calls; ?, frame, registers; clue: assertion, constant, param; unchanged in: - (no address in Complete)<br>tried 2026-12-26: all changes of one statement and their joins, up to four rounds: none settles a place that says what 2002 has; untried: the text of 2002 for the part that Complete rewrote

## combat_creature

- **tried** `t_combat_creature::get_melee_effect(const t_combat_creature &, int, t_effect_map &, const t_attack_angle &, const t_map_point_2d &) const`<br>combat_creature.cpp; 0x444 bytes, there 0x381; 42 calls, there 38; ?, signature, frame; unchanged in: -<br>tried 2026-12-25: the arc breath and its range are Complete's; 2002 asks only for the hydra strike and the three heads, calls get_multi_attack_targets with three arguments and has an iterator more behind the inner list that nothing uses; compiled so: all 38 calls, left 10 differences of 3, 6 and 12 bytes, places in a frame that passes 0x80; untried: none
- **tried** `t_combat_reader::t_combat_reader(t_battlefield &, std::streambuf &, unsigned short)`<br>combat_reader.h; 0x55 bytes, there 0x50; 2 calls; other parameters in 2002; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-25: the version of the saved combat is Complete's; compiled without it: both calls, left 1 byte, another register; untried: none

## dialog_caravan_creation

- **tried** `t_dialog_caravan_creation::buy_clicked(t_button *)`<br>dialog_caravan_creation.cpp; 0x602 bytes, there 0x534; 52 calls, there 45; ?, signature, frame; unchanged in: 2.2<br>tried 2026-12-26: changed: 0x534 bytes and all 45 calls equal without can_act() in front, without m_frame for run_recruit_dialog, without update_state() behind send_caravan and without the last argument of ok_dialog (which 2002 does not have, see ok_dialog in simple_dialog.cpp)
- **ideas** `t_dialog_caravan_creation::init_dialog()`<br>dialog_caravan_creation.cpp; 0x4d31 bytes, there 0x4c3f; 754 calls, there 739; signature, frame, ?, class; unchanged in: -<br>tried 2026-12-26: changed: all 739 calls without the two sorts, the three set_allow_drags(can_act()), m_frame for the four windows and the last argument of ok_dialog. What is left are 3 bytes a use for places in the frame: text, picture, rect, picture_rect and name_rect lie beyond 0x80 in 2002; map, point, location_rect, map_rect, offset and dialog_rect within. Only names or scopes of locals, which docs/todos/leads.md leaves without a second witness; untried: other names

## fireball

- **tried** `-::t_fireball_releaser::compute_origin(const t_map_point_3d &, const t_map_point_3d &) const`<br>fireball.cpp; 0x155 bytes, there 0x15c; 12 calls; ?, frame; unchanged in: 2.2<br>tried 2026-12-26: the 4 bytes in front of sum += step are the long jump over the loop, so only the 3 in front of cell >> 4 are open. Compiled without a change of length: the assignment of cell inside the call, by a cast to t_map_point_2d, by its two members, a t_map_point_2d around the shift; cell = point = ... is 22 shorter; a frame of 0x5c has no place beyond 0x80; untried: none
- **tried** `-::t_cloud_of_confusion::ai_weight(const t_combat_creature &) const`<br>fireball.cpp; 0x17c bytes, there 0x182; 14 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: compiled with a second constant to multiply the result with (* 0.01 * 0.5): equal; Complete has only the one, and the value of the other is not known; untried: none

## map_renderer

- **tried** `t_map_renderer::t_impl::on_terrain_changed_helper(const t_vector_set<t_map_point_2d> &, const std::map<int, int> &, const std::map<int, int> &, t_clip_list &)`<br>map_renderer.cpp; 0x260 bytes, there 0x2ea; 24 calls, there 30; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: 1007 compiled changes: nothing nearer than 240 of 379
- **tried** `t_map_renderer::subtile_hit_test(const t_screen_point &, t_map_point_2d &) const`<br>map_renderer.cpp; 0x260 bytes, there 0x293; 18 calls, there 19; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-25: open, only the editor calls it: 2002 has one assertion more, behind y. Compiled with assert(y >= 0 && y &lt; k_adventure_tile_height - level_top_y * 2): all 19 calls, the one distance in front of the assertion 5 bytes short, so its condition is another one (28 bytes, three comparisons or a longer one); within the bounds tile_top_y and tile_bottom_y it is 11 or 12 short; untried: none

## player

- **tried** `t_player::write(std::streambuf &) const`<br>player.cpp; 0x2ca bytes, there 0x1ee; 23 calls, there 17; ?, class, registers; unchanged in: 2.2<br>tried 2026-12-26: 15 forms more of the loops and the first two statements on the text without the part of Complete: i in each loop, unsigned, short or unsigned char, ++i, i += 1, i != k, a while loop, *(m_keys + i), the version in a local, the cast in the argument, the name with a return: none moves the register; untried: none
- **tried** `t_player::ai_calculate_resource_demand(int)`<br>player.cpp; 0x5ea bytes, there 0x5ed; 54 calls; frame; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all 54 calls at their distances but for 3 bytes: the last member of new_option (type) lies beyond 0x80 in 2002, so there are 4 bytes more in front of new_option. t_production_option itself is not larger: std::_Median, which takes three by value, has the length of 2002 with 0x38 bytes and not with 0x3c. No byte of the code belongs to the 4 bytes, so 2002 declares a local that it neither sets nor reads; its name cannot be told. Other names for the locals do not do it: creature under a name in front of new_option in the table moves the distances in front of push_back too

## report_combat_results

- **tried** `post_process_combat_results(t_creature_array **, t_player **, t_creature_array *, t_combat_result, t_window *, const t_town *, const t_combat_escape_data &)`<br>report_combat_results.cpp; 0x57c bytes, there 0x4ff; 60 calls, there 41; other parameters in 2002; ?, frame, registers; unchanged in: 2.2<br>tried 2026-12-25: compiled with the parameters of 2002, the map from the armies or the town, and find_nearest_town and get_name for the names of Complete: all calls equal but one that has 18 bytes and builds an array of 2 without a destructor, behind texts; with it 11 bytes and the places of two locals are left, not known; if (resurrects[side]) is from it; untried: none
- **tried** `check_for_prisoners(t_creature_array &, t_player *, t_creature_array &, t_player *, const t_adv_map_point &, t_town *, t_artifact_list &, bool)`<br>report_combat_results.cpp; 0x692 bytes, there 0x719; 59 calls, there 73; other parameters in 2002; ?, registers, frame; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: compiled without keeps_artifacts, with new t_town_prisoner and the dialog of show_prisoner_message in it: all calls equal; left are 5 bytes less in front of the loop over the towns, not known, and 3 for the place of one temporary; town = 0 with a second test and the color in a local are from it; untried: none

## saved_combat

- **tried** `t_saved_combat::launch(t_adventure_map *, t_adventure_frame *)`<br>saved_combat.cpp; 0xa1b bytes, there 0x231; 111 calls, there 37; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-25: compiled without Complete's part (the local and remote sides, the listener, the timer, the holder): 32 of 37 calls equal; left: the five behind set_in_combat(false) at the end, f f 10 b 15, a virtual function of m_context last; untried: none
- **tried** `t_saved_combat::read(std::streambuf &, t_adventure_map *)`<br>saved_combat.cpp; 0x463 bytes, there 0x280; 51 calls, there 25; ?, frame; unchanged in: -<br>tried 2026-12-25: compiled without Complete's local context, versions 1 and 2, the coliseum, the second and third argument of the readers: all 25 calls equal; left: 13 bytes in the switch over the kinds, which 2002 has fewer of; untried: none

## sound

- **tried** `-::t_sound_player::update()`<br>sound.cpp; 0x29c bytes, there 0x1c0; 19 calls, there 14; frame, ?; clue: constant; unchanged in: 2.2<br>tried 2026-12-26: changed: the switch over the two halves and the question whether the sound still plays are Complete's; 2002 has in their place one call of the buffer whose answer nobody reads, which 1.1 of July 2002 has not. Compiled with one unsigned long status = 0 at the top, set to a number again in front of SetVolume, and if (status == 0) m_buffer->GetStatus(&status); behind the block: equal (0x1c0, 14 calls; ours 0x29c, 19). status = m_buffer->SetVolume(m_volume) and a second call with a member of the player behind the block is equal, too, so the words are not known
- **tried** `-::t_sound_player::create_buffer()`<br>sound.cpp; 0x1ff bytes, there 0x205; 21 calls, there 22; ?, registers; unchanged in: 2.2<br>tried 2026-12-26: changed: the third argument of t_direct_sound_object::create_buffer is a bool of the player (m_is_streamed; m_is_finished has the same length), not the flags, and exact in Complete. With it only what Complete changed is left: compiled without m_state = k_play_state_none and with create_events(m_buffer_size) behind the assert equal to 2002 (0x205, 22 calls; ours 0x201, 21)

## spellbook_window

- **tried** `t_spellbook_window::create_spell_icons(t_screen_point)`<br>spellbook_window.cpp; 0x10f0 bytes, there 0x10db; 144 calls, there 143; ?, frame, registers; unchanged in: -<br>tried 2026-12-26: the Chinese edition differs only by the localizer: a font 4 higher for the name of the spell and no shadow for it, with these two our text is the same there; without the shift of the cost and with one rectangle more behind image_rect, and with other names for six locals by their places (col, row_name, icon_bounds, charge_background, spell_rect, name_background_bounds; they stand in the source now, exact): 143 calls, all distances but one of 3 bytes: columns lies 4 bytes nearer than in 2002, so one more local of 4 bytes stood in front of it that no code uses
- **tried** `t_spellbook_window::all_spells_click(t_button *)`<br>spellbook_window.cpp; 0x6b bytes, there 0x71; 5 calls; frame; clue: param; unchanged in: offsets in 2.2<br>tried 25 December by the search tool: a third question in the first condition (9 bytes, button != 0 twice) is equal to 2002 and exact in Complete; what it asks is not known, so it is not put in

## summoning_spell

- **tried** `t_summoning_spell::begin_casting()`<br>summoning_spell.cpp; 0x4ad bytes, there 0x2ef; 50 calls, there 30; frame, class, ?; unchanged in: -<br>tried 2026-12-25: 2002 asks for the player and gives it to the creature, as in cast_and_mirror (compiled in, the call agrees), and has no message when there is no room; the rest of the difference is Complete's own code; untried: none
- **tried** `get_summoning_value(const t_combat_creature &, const t_combat_creature &, t_creature_type, int)`<br>summoning_spell.cpp; 0x3d7 bytes, there 0x3ff; 36 calls, there 37; ?, signature, frame; unchanged in: -<br>tried 2026-12-26: all changes of one statement and their joins: from 81 to 29 of the measure with the caster's controller asked in an assertion or a bool and stack != 0 once more; left -18, 4 and 6 bytes; untried: none

## town_prison_window

- **tried** `t_town_prison_window::create_frames(const t_screen_point &, int, t_window *)`<br>town_prison_window.cpp; 0x837 bytes, there 0x82a; 73 calls; frame, ?; clue: param; unchanged in: -<br>tried 2026-12-26: 1109 compiled changes: nothing nearer than 77 of 104. By the frame, without the listener: button, name, hero, color and layer within 0x80, origin, position, rings and button_position beyond; left are 4 bytes less in front of one t_bitmap_layer_window and 12 more in front of one get_rect
- **ideas** `t_town_prison_window::t_town_prison_window(t_town *, t_adventure_frame *, t_window *)`<br>town_prison_window.cpp; 0x1460 bytes, there 0x141c; 181 calls, there 179; ?, signature; clue: listener; unchanged in: -<br>tried 2026-12-26: 2002 has a member m_frame of its own (Complete has it from the listener), no last argument of ok_dialog and one std::vector of pointers less (0x19 bytes and one call of a constructor; m_unknown_e4 or one of the four beside it): with these 178 of 179 distances. Left: 1 byte less in the statement of m_portrait, where the flag of its temporary is set, or al, 1 there and or ecx, 1 here: one register more or less was loaded in front of it with the same length, and m_flag and m_banner below agree again; untried: another parent of the portrait that is read through a near pointer (3 + 3 bytes for our 6 of this)

## adv_blacksmith

- **tried** `t_adv_blacksmith::create_items_list()`<br>adv_blacksmith.cpp; 0x51d bytes, there 0x44a; 52 calls, there 43; other parameters in 2002; frame, ?, registers; unchanged in: 2.2<br>tried 2026-12-25: compiled with arrays of t_artifact_type for the three arrays of artifacts and with one class: 40 of 43 distances equal. Left: 36 bytes and one call between the test at the start and get_allowed_artifacts (38, 20, 25 there; 29, 18 here), not known; Complete has nothing there; untried: none

## adv_object_model

- **tried** `t_adv_object_model_base_base::write_footprint(std::streambuf &) const`<br>adv_object_model.cpp; 0x1b9 bytes, there 0x1c0; 12 calls; ?; clue: constant; unchanged in: - (no address in Complete)<br>tried 2026-12-26: equal to 2002 with int i = 0; behind the third put, as if left over from the loops that write_bool_array has now; nothing reads it and nothing tells the name, so it is only noted (the function is not in Complete)

## adventure_events_mover

- **tried** `t_adventure_event_mover::preprocess_path(const t_adventure_path &, t_level_map_point_2d)`<br>adventure_events_mover.cpp; 0xec bytes, there 0xf7; 6 calls; frame, ?; clue: local; unchanged in: - (no address in Complete)<br>tried 2026-12-26: 157 compiled changes: the distances are 3 and 8 bytes, as one int set from a variable outside of the function. Nearest: the 0 of the loop with a name (2 bytes left); no form is equal

## adventure_events_set_owner

- **tried** `t_adventure_event_set_owner::t_adventure_event_set_owner(t_army *, int)`<br>adventure_events_set_owner.cpp; 0xc3 bytes, there 0xca; 4 calls; ?; clue: constant; unchanged in: - (no address in Complete)<br>tried 2026-12-25: m_is_valid = true; in front of m_object_id makes it equal (0xca, 4 calls), as would any one bool member; not equal are an int const, an int local and m_unknown_34 = 0. Nobody calls the constructor in Complete, and neither 1.0 nor the Mac has it, so which member it was cannot be told and it is not in the source; untried: none

## adventure_map

- **tried** `t_adventure_map::get_percent_explored(int) const`<br>adventure_map.cpp; 0x101 bytes, there 0x104; 8 calls; frame; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: explored_count * 1.0f / tile_count and one local of 4 bytes that nothing reads: equal to 2002, and exact in 1.1 and Complete; what the local is called is not known; untried: none

## adventure_sounds

- **ideas** `handle_adventure_sound_minimization(bool)`<br>adventure_sounds.cpp; 0x2a9 bytes, there 0x2b1; 28 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: read again with the 8 bytes behind the loop: was_minimized = minimized (3 + 5), or a global number into a local that nothing reads (mov eax, [g] 5, mov [ebp-n], eax 3); no release stores was_minimized there, so the second; untried: which global

## ai_combat_data_cache

- **tried** `t_ai_combat_data_cache::generate_base_area_effect_point_set(t_area_effect_shape, bool, t_area_effect_point_set &)`<br>ai_combat_data_cache.cpp; 0xaaa bytes, there 0xaaf; 111 calls, there 112; other parameters in 2002; frame, signature, ?; unchanged in: -<br>tried 2026-12-26: without is_fire and the largest shape, with asserts for !empty() and size(), and with case 0: return; in the switch (its table begins at 0 there and it has 5 bytes for a way out; in the source now, exact): all 112 calls, all distances but one: 2 bytes behind the assert of size(), as long as a short jump

## army_dialog_garrison

- **tried** `t_army_dialog_garrison::get_artifact_pile_position(t_adv_map_point &, t_counted_ptr<t_adv_artifact_pile> &)`<br>army_dialog_garrison.cpp; 0x29f bytes, there 0x2bb; 11 calls, there 12; ?; clue: assertion; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all changes of one statement and their joins: none identifies the assertion; untried: none

## army_mover

- **tried** `t_army_mover::enter_new_square()`<br>army_mover.cpp; 0x546 bytes, there 0x822; 42 calls, there 69; ?, frame, registers; unchanged in: 2.2<br>tried 2026-12-26: with a second assertion (m_steps_left > 0 or another int against 0), a third point without a value behind start and end, the steps written out as in the 1.1 of July 2002 (0x532cc0) and t_level_map_point_2d const& position in front of them, which update_active_sounds gets: 69 calls, all distances but two of 3 bytes: difference lies far in the frame there, though all named locals together take 0x74 bytes. (end - start) * m_scale without the local is wrong (the factor is loaded too early), t_screen_point const& difference has the first 3 bytes and then 3 too many; all of them are exact in Complete. Changed by Complete: play_walking_sound

## attackable_obstacle

- **tried** `t_attackable_obstacle::place(t_battlefield &, const t_map_point_2d &)`<br>attackable_obstacle.cpp; 0x1a2 bytes, there 0x1b7; 17 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: all changes of one statement and their joins: cell.row in a bool leaves 3 of the 18 bytes, without a reason; untried: none

## basic_dialog

- **tried** `t_basic_dialog::add_display_window(t_window *, const std::string &)`<br>basic_dialog.cpp; 0x1d1 bytes, there 0x1e7; 21 calls; ?; unchanged in: 2.2<br>tried 2026-12-26: int length = caption.length(); as in set_text (now in the source) and int width; if (length > 20) width = 160; else width = 80; behind it, with 160 left in the call: equal (0x1e7, 21 calls), and Complete exact. The three numbers are not known, so the second statement stands in a comment. length() * 10 + 40 limited to 160 is equal, too. Not: ?: (-1 and +2), width in the call (+1 or +3 and a register), length * 10 limited (-3); untried: none but the numbers

## beastmaster_hut

- **tried** `t_beastmaster_hut::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>beastmaster_hut.cpp; 0xa74 bytes, there 0xa74; 106 calls; signature; unchanged in: 2.2<br>tried 2026-12-25: nested if around the learning; the rest are signatures: learn_skill and update_class had a bool more in 2002, ok_dialog one less; compiled with them: equal to 1.0 of 2002; 1.1 has two size() of the library's vector in the other order, not known why; untried: none

## bitmap_group_window

- **ideas** `t_bitmap_group_window::set_bitmaps(const t_cached_ptr<t_bitmap_group> &, int)`<br>bitmap_group_window.cpp; 0x183 bytes, there 0x18f; 22 calls; frame; unchanged in: - (no address in Complete)<br>tried 2026-12-26: never called in Complete. 12 bytes between point = ... top_left() and m_origin = ... are a copy of a point from local to local; tried: an origin of its own, point or origin declared where it is set, chained and doubled assignments, all worse or still 12 short; untried: what the copy is for

## carryover_data

- **tried** `t_carryover_data::add(const t_artifact &, t_player_color)`<br>carryover_data.cpp; 0x86 bytes, there 0x39; 4 calls, there 3; other parameters in 2002; ?; unchanged in: -<br>tried 2026-12-26: changed: 2002 had add(const t_artifact &) and lists of t_artifact without the colour; its three places (0x39; 16 25 2f) are those of our private add(const t_carryover_artifact &), get_icon, operator[] of the vector and push_back

## castle_gate

- **tried** `t_castle_gate::t_castle_gate(t_battlefield &, const t_combat_object_model_cache &, t_town_type)`<br>castle_gate.cpp; 0x19a bytes, there 0x1b3; 7 calls, there 8; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-25: 2002 took the town and asks it for its type, k_town_none without one; compiled so: all 8 calls, left 2 bytes in front of get_type(); untried: none

## combat_ai_melee_action

- **ideas** `get_alternate_move_time(const t_combat_creature &, const t_map_point_2d &, t_counted_ptr<t_abstract_combat_object> &, t_map_point_2d &)`<br>combat_ai_melee_action.cpp; 0x3ef bytes, there 0x40e; 35 calls; ?, registers, frame; clue: param; unchanged in: -<br>tried 2026-12-26: all changes of one statement and their joins: an assertion (turns > 0) and turns = 0 take it from 76 to 50 of the measure; left 11, -1, 2, -25, 2, 6 and 2 bytes, the last two in front of two assertions; untried: the size of the path in a local in front of the comparison

## combat_path_finder

- **tried** `t_combat_path_finder::generate_paths()`<br>combat_path_finder.cpp; 0x856 bytes, there 0x856; 31 calls; ?, registers; unchanged in: -<br>tried 2026-12-26: with get_direction_offset(direction) for the table, a cost of 16 bits, and attack_distance and is_in_attack_reach set before the cost in both parts for an attack 3 bytes are left between the test of is_obstacle and the second push; table, 32 bits and order are those of Complete. 34 forms of that part: a local for the old cost (int +0, unsigned short 10 longer, short 1), one for the new cost (6 to 7 longer), the comparison turned or as a difference (2 bytes), == true at a bit (1 byte each), a chained assignment into cost or blocked_cost (5 to 6 longer), nested tests, + 0, 1 + 1: none. The part behind it stays equal only if the number of registers used up there does not change (mod 3), so the 3 bytes are one more operation on a register with a small number, or its store. 1.1 has old.cost > movement and (direction & 1) + 2 twice, as Complete; old_data.cost >= movement + 1 is equal, but nothing speaks for that text; untried: none

## combat_spell_single_target

- **tried** `-::t_town_gate::begin_casting()`<br>combat_spell_single_target.cpp; 0x424 bytes, there 0x3fc; 43 calls, there 45; signature, ?, registers, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: not compiled in 2002's form; left: behind the end of the first test 2002 has other calls (1c f 21 f 8 11, then begin_spell at 25) where Complete reads t_combat_escape_data; f and 21 fit a pointer that is tested for 0 and a virtual function of it; the four texts stand behind three tests (25 9, 1e 9, 19 9, c 9) and not in a switch, and ok_dialog has one argument less (-2 twice); its battlefield has find_nearest_town(bool, bool &, bool &) const, which Complete has not and which may be one of the calls, not proven; untried: none

## compressed_filter

- **tried** `t_deflate_filter::overflow_compress(int)`<br>compressed_filter.cpp; 0x1ae bytes, there 0x1af; 17 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 92 compiled changes of one statement: nothing nearer; 1 byte, a register, is left at the last setp

## convert_16_bit

- **tried** `set_pixel_masks(unsigned short, unsigned short, unsigned short)`<br>convert_16_bit.cpp; 0x2ed bytes, there 0x307; 8 calls; constant, ?, registers; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 799 compiled changes: nothing nearer than 17 of 27 (constants with a name)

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

## external_string

- **never** `t_external_string::load_all()`<br>external_string, file not known; 0xee bytes, there 0x1be; 12 calls, there 19; ?, frame, registers; unchanged in: - (no address in Complete)

## font

- **tried** `t_font::wrap_text(t_string_vector &, const char *, int) const`<br>font.cpp; 0x41e bytes, there 0x423; 43 calls; frame, registers; clue: param; unchanged in: 1.0, 2.2<br>tried 2026-12-26: 1034 compiled changes: an int with the value 0 in the loop takes the 6 bytes; 1 byte (a register) behind the loops stays

## game_application

- **tried** `t_game_application::update_cursor(t_window *, const t_screen_point &)`<br>game_application.cpp; 0x1ec bytes, there 0x1f5; 33 calls; ?; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 197 compiled changes: && main_window != 0 leaves 3 bytes, for main_window is a local near the frame; a global has them, and which one is not known

## game_window

- **tried** `t_window::open(const t_screen_rect &, t_window *)`<br>game_window.cpp; 0xc8 bytes, there 0xe6; 8 calls, there 9; frame, ?; clue: constant; unchanged in: 1.0, 2.2<br>tried 2026-12-26: 133 compiled changes: window declared, then set, and is_open() kept in a bool: 11 of 68 left (+1, -2, +7); assert(parent != 0) in front: 24 left. No form is equal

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

## play_combat_animation

- **ideas** `t_play_combat_animation::t_play_combat_animation(t_combat_creature &, t_direction, t_combat_actor_action_id, bool)`<br>play_combat_animation.cpp; 0x24a bytes, there 0x214; 24 calls, there 21; ?; unchanged in: -<br>tried 2026-12-26: all changes of one statement and their joins: from 142 to 130 of the measure with the two branches turned; untried: the names of the two functions out of the creature's functions without arguments that 2002 has and Complete lacks

## quest_site

- **ideas** `t_quest_origin_site::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>quest_site.cpp; 0x489 bytes, there 0x4e3; 35 calls, there 37; ?, signature, registers, frame; unchanged in: -<br>tried 2026-12-26: 739 compiled changes of one or two statements: an assertion with a question about the army in front of the owner leaves 5 bytes there. Read: 2002 has the calls 0x21, 0x18 and 0x1d behind the constructor of self where ours has get_owner() at 0x1c, and all is equal from its result on. A virtual bool of the site itself (21 bytes) with return and the destructor of self fits the first two and leaves 3 bytes in front of get_owner(); untried: which function

## random_town

- **tried** `t_random_town::preplacement(t_adventure_map &, int)`<br>random_town.cpp; 0x332 bytes, there 0x34d; 33 calls, there 34; ?, registers; unchanged in: 2.2<br>tried 2026-12-26: 313 compiled changes: the alignment as a local of its own and the player as a reference: 54 of 68 left; the call behind get_alignment() is not known

## run_combat

- **tried** `run_combat(t_combat_context &, bool, bool)`<br>run_combat.cpp; 0xe0a bytes, there 0x9ba; 131 calls, there 105; ?, frame, registers, signature; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: compiled without Complete's part (escape data, timer, loop over the armies, question to the other player, difficulty): the statements in front, both quick branches and the end equal 2002 but for places beyond 0x80; the test of a human player stands written out twice there, as here now; left: the network game, 27 calls between ~t_simulated_combat and the window, which Complete replaced; not written out; untried: none

## sanctuary

- **tried** `-::t_dialog_sanctuary::t_dialog_sanctuary(t_adventure_frame *)`<br>sanctuary.cpp; 0xbf6 bytes, there 0xbce; 106 calls, there 105; other parameters in 2002; ?, registers; unchanged in: -<br>tried 2026-12-25: compiled without the base t_adventure_frame_listener: all 105 calls at the distances of 2002; untried: none

## scale_bitmap

- **tried** `draw_scan_line(const t_bitmap_layer_24 &, int, t_int_pixel *, int, int)`<br>scale_bitmap.cpp; 0x30a bytes, there 0x34b; 9 calls, there 10; ?; clue: assertion; unchanged in: 1.0, 1.1, 2.2<br>tried 2026-12-26: 2265 compiled changes, among them assertions at each statement: nothing nearer than 82 of 186

## script_change_owner

- **ideas** `t_script_change_owner::execute(const t_script_context_army &, t_counted_ptr<t_script_action_execution_context> &) const`<br>script_change_owner.cpp; 0x70 bytes, there 0xcf; 5 calls, there 8; other parameters in 2002; ?; unchanged in: -<br>tried 2026-12-26: 1.1 of July 2002 (0x3a0d70) asks if (context.army->get_owner() == 0) and has a t_army* in the context; Complete and October have not. The first of the three assertions has 17 bytes of test: context.army != 0 && context.adventure_map != 0 fits, or context.army != 0 alone and one local more; the second 8, context.army != 0; the third 10 bytes, which fits a comparison of a local with context.army; untried: that local and where it is set

## script_targeting

- **ideas** `select_army_by_target(t_script_army_target, const t_creature_array *, const t_creature_array *, const t_creature_array *)`<br>script_targeting.cpp; 0x73 bytes, there 0x76; 2 calls; ?; clue: local; unchanged in: 1.0, 1.1, 2.2<br>equal to 2002

## simple_dialog

- **tried** `yes_no_dialog(const std::string &, t_screen_point, bool)`<br>simple_dialog.cpp; 0x26 bytes, there 0x13b; 2 calls, there 17; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-26: changed: 2002 has only the one with a text and a point, and there it has the body that Complete has in the one with four parameters: with the cancel button, the text, the ok button, open and run_modal, without the default result: equal (0x13b, 17 calls)

## simulated_combat

- **ideas** `t_simulated_combat::choose_action(t_simulated_combat_creature &)`<br>simulated_combat.cpp; 0x32e bytes, there 0x332; 34 calls; frame, registers; unchanged in: 2.2<br>tried 2026-12-26: 11 forms of can_shoot, none equal. Read by the lengths: +3 in front of the first can_shoot(), -1 up to the second, +2 up to do_ranged_attack. The -1 is a test of the flag in eax for edx, so 2002 loads one more register in front of it, and the +3 has room for just that load. can_shoot as an int: 0, +3, +6; as the expression distance != 0 && ...: +7, -18, +3; ? : +7, -2, +3; if (distance != 0) can_shoot = creature.can_shoot(): +3, +9; can_shoot = theirs >= ours at the end: +3, -1, +1; the comparison the other way round or both calls in it: no better; untried: a member of an object in place of distance in the first test (1.1 of July tests distance)

## sorted_clip_list

- **ideas** `quadnode_intersect_with_rect(t_quadtree_node &, t_screen_rect &)`<br>sorted_clip_list.cpp; 0x41 bytes, there 0xb1; 0 calls, there 3; ?; unchanged in: - (no address in Complete)<br>tried 2026-12-26: read by the lengths, nothing compiled: with five or more dwords of locals the prologue is 0x16, and each of the two calls has 13 bytes in front of it, as a member function of a local that gets eight bytes by value through a pointer (3 + 3 + 1 + 2 + 1 + 3), so the two may make a local from node.area and from rect; no std::max and no contains has that length. Behind them stand 98 bytes, 32 for four comparisons of locals or 54 for our four; untried: a class of its own for the two sides of a rectangle

## split_creatures_dialog

- **tried** `t_split_creatures_dialog::t_split_creatures_dialog(t_creature_type, int, int, t_adventure_frame *, int, int)`<br>split_creatures_dialog.cpp; 0xe17 bytes, there 0xd7c; 129 calls, there 123; other parameters in 2002; ?, frame; unchanged in: -<br>tried 2026-12-25: exact with both; compiled with the parent window in place of the frame, without the listener and the interruption, and with add_text(format_string(...), "title") as the title: all 123 calls. Left: three times 3 bytes for the temporary with "title", which lies less than 0x80 from ebp there; untried: none

## stationary_combat_object

- **ideas** `t_stationary_combat_object::place_during_read(t_battlefield &)`<br>stationary_combat_object.cpp; 0x8c bytes, there 0xcc; 7 calls, there 11; ?; unchanged in: offsets in 1.0, offsets in 1.1, 2.2<br>tried 2026-12-26: all changes of one statement and their joins: none nearer. By the bytes the first call behind place_object has 11 bytes in front, as F(this) of the battlefield or F(battlefield) of the object with an answer of 8 bytes (the frame has 8 bytes more), and the second asks this answer without arguments for a bool. t_battlefield has no such function in the map, and no struct of 8 bytes a question like it; untried: the same with a bool as argument of the second call and a pointer beyond 0x80 for the first

## summon_obstacle

- **ideas** `-::t_summon_smoke::impact(t_counted_ptr<t_combat_creature>, t_map_point_2d)`<br>summon_obstacle.cpp; 0x50f bytes, there 0x515; 56 calls; frame; unchanged in: 2.2<br>tried 25 December by the search tool: only a local that nothing reads (int or bool) gives the size of 2002, and with it Complete's code is another one, so it is not in the source; untried: a local of 4 bytes that both have, for example a copy of a parameter

## town_list_window

- **ideas** `t_town_list_window::update()`<br>town_list_window.cpp; 0x45c bytes, there 0x47a; 49 calls; ?, frame; unchanged in: offsets in 1.0, offsets in 1.1, offsets in 2.2<br>tried 2026-12-26: 30 bytes more around position, 27 in front of it and 3 behind, read as statements: count = 0 in front and three ints set to a constant that lie beyond 0x80 (10 bytes each, two in front and one behind) would be 30, but five sets of names for them all lie near, for nothing in the frame is large enough; int = m_selected - m_first_visible gives the 27 and not the 3; the like of t_army_list_window::update has nothing of the kind; 266 compiled changes in two rounds, none; untried: a large unread local without a constructor, behind which count or the constants would lie beyond 0x80

## turn_duration_timer

- **tried** `t_turn_duration_timer::on_idle()`<br>turn_duration_timer.cpp; 0x99 bytes, there 0x49; 7 calls, there 3; ?; unchanged in: 2.2<br>tried 2026-12-26: changed: the unit turn_duration_timer did not exist in 2002: the class stood in adventure_frame.cpp, with a constructor without parameters and init(frame) (0x41 and 0x40 bytes), without a window, suspend() or on_time_expired(), and t_adventure_frame had reset_, pause_ and unpause_turn_time(). Its on_idle (0x49, 3 calls) fits if (m_map == 0 \|\| a bool \|\| m_map->f() == 0) return; and one more call; Complete wrote the class anew

## Doubt: called a change of Complete, but 1.1 has the code

In 14 of the 1,155 functions that Complete changed by their notes, the program of July 2002 has Complete's code to the byte. So the release did not change. Either the difference leaves no trace in a release, as an assertion or a test that the call makes itself, or the branch of 2002 changed the function and Complete does not descend from that, or the form is ours to find.

- `t_academy::ai_value(const t_adventure_ai &, const t_creature_array &, int) const` (academy): changed: a form of the debug build's branch alone; 1.0, 1.1, January 2003 and Complete pass the 1000. Compiled with hero->get_experience_needed_for_next_level() for the experience and the variable unused: equal; the reference to the stack and the nested condition come from there
- `t_adventure_event_update::write(std::streambuf &)` (adventure_events_update): m_has_new_model is Complete's, else equal to 2002; compiled so: equal
- `t_saved_combat::get_battlefield()` (adventure_map): changed: as in 2002, only the member's place differs
- `t_artifact_value_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect &)` (ai_value): changed: (25 December, see below: the version of 2002 is compiled and equal) exact in Complete; 99.99 against the Chinese edition (87.48 before), left there: the destructor call at +0x3f5 leads to ~set and with us to ~_Tree. 1.0 and 1.1 have the code of Complete: const sets, iterators without a value in the declaration; the debug build has another version of the function. As it was before (sets not const, iterators with their value) compiled without Complete's silence in the last case (2002 has one more local set to a constant beside best, and behind the loop adds hero->ai_value() times one factor to m_value): equal; whether the factor is a constant, or best times that local, the bytes do not tell; July 2002 has the present form; untried: none
- `t_army_mover::activate_trigger()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_enemy_army_attack::activate_trigger()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal; the angle is a local
- `t_enemy_army_attack::on_end()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_combat_path_finder_base::get_path(t_map_point_2d, t_combat_path &)` (combat_path_finder_base): compiled without the 32 bits of the cost: equal
- `t_inflate_filter::underflow_compress()` (compressed_filter): tried 2026-12-26: without any jump behind m_at_end = true, or with continue there: equal (0x331, 25 calls), but the release then does not leave the loop at once, and 1.0, 1.1, the 1.x of January 2003 (0x203ee0) and Complete all jump out there. Nine more forms: if (result != Z_STREAM_END) continue; in front (-5), else continue (-5), continue at the end of the branch that inflates (-5), without the else (-5), assert(m_is_inflating) (-10), the test turned round (other order); untried: none that keeps the jump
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
