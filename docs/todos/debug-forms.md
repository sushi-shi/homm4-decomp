<!-- Written by `homm4 sema open --write-readme`; do not edit. -->
# Forms of 2002

The debug build of 28 October 2002 survives as a linker map: the size of each function and the places of its calls. A function of ours that differs there has a form that the developers did not write, or Complete changed it. This page is the memory of that work: what is left, and what was compiled already with which result, so that nobody compiles the same form again. [How to read the map and which forms worked](../matching/README.md#forms-of-2002).

The notes come from the ledger, `config/inlines/read/FILE.tsv`. Write one with `homm4 sema inlines --read --again --note 'tried DATE: the forms, with what each gave; untried: the next idea' FUNCTION`, and this page again with the command above. `homm4 sema open UNIT` shows one unit with its objects as they are.

| Functions that 2002 has too | |
| --- | ---: |
| equal to 2002: the size and every call | 10,261 |
| changed by Complete, or in the branch of 2002 alone: compiled so it was equal, or the difference is accounted for | 1,060 |
| open: looked at, with an idea that nobody compiled | 205 |
| open: never looked at | 2 |
| open: tried out, no idea left | 67 |
| of those that Complete changed, 1.1 of July 2002 has the code to the byte: [doubt](#doubt-called-a-change-of-complete-but-11-has-the-code) | 10 |
| of all these, with other parameters or another result in 2002: 79 equal, 213 changed by Complete, 55 open (1 never looked at) | 347 |
| made by the compiler for a class that differs, [no reason written](#made-by-the-compiler) | 4 |
| initializers of variables that differ, most often tables with other entries; not looked at one by one | 3 |
| of 2002, not in our source, and not explained | 9 |

All debug objects were made from the sources as they are.

"Unchanged in" names the older programs that have Complete's code of the function. The source of the debug build is that of the 1.x versions. So a function that stands in 1.1 of July 2002, too, has not changed, and its difference is ours to find. If only 2.2 of October 2002 has it, the add-on can have changed it. "offsets": the same instructions, but a class has grown. "no address": Complete has no code of its own for it.

A clue is a length that had one cause wherever somebody found it; `homm4 sema open --clue NAME` lists its functions:

| Clue | What to try first | Open functions |
| --- | --- | ---: |
| param | 10 bytes more, or 6 with a short jump, in a condition: one more `&& param != 0`. The release drops it where the function has returned for it | 20 |
| nesting | 1 byte at the first condition that differs. Fewer: the body stands inside the condition (`je` over it, 6 bytes). More: the test ends in return or continue (`jne` and `jmp`, 7 bytes) | 0 |
| local | 3 bytes in front of the first call: one local more or fewer, often one variable for two loops | 13 |
| rows | 7 bytes more where a loop begins: `offset.column = 0;` in front of `for (offset.column = 0; ...)` | 2 |
| constant | 7 bytes more elsewhere: `int const k_x = N;` in the function | 24 |
| players | two calls more of 7 bytes at get_player(i): `*m_map->get_players()[i]` | 0 |
| assertion | one call more and 26 to 33 bytes: an assertion. 26 or 29 for a local or `false`, 28 or 31 for the first member of a parameter, 29 or 32 for another member; the higher number is a line above 127 | 9 |
| listener | the base t_adventure_frame_listener, only in Complete, and something else besides | 5 |

| Unit | Equal | Changed by Complete | Open | Ideas | Never | Tried |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [adventure_frame](#adventure_frame) | 75 | 46 | 21 | 14 | 0 | 7 |
| [battlefield](#battlefield) | 201 | 51 | 21 | 14 | 0 | 7 |
| [adventure_ai](#adventure_ai) | 134 | 19 | 14 | 12 | 1 | 1 |
| [adventure_map](#adventure_map) | 259 | 44 | 9 | 8 | 0 | 1 |
| [combat_window](#combat_window) | 39 | 34 | 8 | 6 | 0 | 2 |
| [town](#town) | 129 | 17 | 7 | 7 | 0 | 0 |
| [windows_game](#windows_game) | 58 | 3 | 7 | 2 | 0 | 5 |
| [hero](#hero) | 165 | 20 | 6 | 6 | 0 | 0 |
| [main_menu](#main_menu) | 27 | 24 | 6 | 6 | 0 | 0 |
| [spellbook_window](#spellbook_window) | 45 | 3 | 5 | 4 | 0 | 1 |
| [adventure_path_finder](#adventure_path_finder) | 30 | 0 | 4 | 2 | 0 | 2 |
| [army](#army) | 93 | 11 | 4 | 4 | 0 | 0 |
| [combat_ai](#combat_ai) | 7 | 8 | 4 | 3 | 0 | 1 |
| [combat_creature](#combat_creature) | 238 | 22 | 4 | 2 | 0 | 2 |
| [simulated_combat](#simulated_combat) | 58 | 3 | 4 | 4 | 0 | 0 |
| [town_window](#town_window) | 70 | 29 | 4 | 4 | 0 | 0 |
| [adventure_enemy_marker](#adventure_enemy_marker) | 13 | 1 | 3 | 3 | 0 | 0 |
| [ai_combat_data_cache](#ai_combat_data_cache) | 31 | 8 | 3 | 1 | 0 | 2 |
| [blacksmith_window](#blacksmith_window) | 10 | 6 | 3 | 3 | 0 | 0 |
| [combat_obstacle_placer](#combat_obstacle_placer) | 14 | 3 | 3 | 3 | 0 | 0 |
| [recruit_dialog](#recruit_dialog) | 13 | 2 | 3 | 3 | 0 | 0 |
| [saved_combat](#saved_combat) | 13 | 7 | 3 | 1 | 0 | 2 |
| [simple_dialog](#simple_dialog) | 2 | 2 | 3 | 3 | 0 | 0 |
| [sound](#sound) | 37 | 5 | 3 | 3 | 0 | 0 |
| [adv_altar](#adv_altar) | 10 | 0 | 2 | 1 | 0 | 1 |
| [adv_blacksmith](#adv_blacksmith) | 1 | 1 | 2 | 0 | 0 | 2 |
| [adventure_spell](#adventure_spell) | 13 | 8 | 2 | 1 | 0 | 1 |
| [ai_value](#ai_value) | 97 | 3 | 2 | 1 | 0 | 1 |
| [artifact_properties](#artifact_properties) | 11 | 1 | 2 | 1 | 0 | 1 |
| [attack](#attack) | 15 | 2 | 2 | 0 | 0 | 2 |
| [basic_dialog](#basic_dialog) | 48 | 2 | 2 | 2 | 0 | 0 |
| [buy_building_window](#buy_building_window) | 2 | 4 | 2 | 1 | 0 | 1 |
| [castle_window](#castle_window) | 3 | 5 | 2 | 2 | 0 | 0 |
| [chain_lightning](#chain_lightning) | 9 | 0 | 2 | 2 | 0 | 0 |
| [combat_ai_melee_action](#combat_ai_melee_action) | 20 | 4 | 2 | 2 | 0 | 0 |
| [combat_spell_single_target](#combat_spell_single_target) | 219 | 3 | 2 | 1 | 0 | 1 |
| [dialog_caravan_creation](#dialog_caravan_creation) | 17 | 13 | 2 | 2 | 0 | 0 |
| [dialog_caravan_view](#dialog_caravan_view) | 6 | 2 | 2 | 0 | 0 | 2 |
| [fireball](#fireball) | 54 | 3 | 2 | 1 | 0 | 1 |
| [kingdom_overview_window](#kingdom_overview_window) | 28 | 13 | 2 | 2 | 0 | 0 |
| [mage_guild_window](#mage_guild_window) | 19 | 1 | 2 | 1 | 0 | 1 |
| [map_renderer](#map_renderer) | 205 | 12 | 2 | 1 | 0 | 1 |
| [player](#player) | 84 | 25 | 2 | 2 | 0 | 0 |
| [quest_site](#quest_site) | 45 | 7 | 2 | 2 | 0 | 0 |
| [report_combat_results](#report_combat_results) | 8 | 8 | 2 | 0 | 0 | 2 |
| [script_increase_experience](#script_increase_experience) | 0 | 4 | 2 | 2 | 0 | 0 |
| [summoning_spell](#summoning_spell) | 8 | 2 | 2 | 1 | 0 | 1 |
| [town_prison_window](#town_prison_window) | 4 | 2 | 2 | 2 | 0 | 0 |
| [abstract_combat_object](#abstract_combat_object) | 34 | 2 | 1 | 0 | 0 | 1 |
| [adv_abandoned_mine](#adv_abandoned_mine) | 25 | 6 | 1 | 1 | 0 | 0 |
| [adv_dwelling](#adv_dwelling) | 27 | 7 | 1 | 0 | 0 | 1 |
| [adv_mages_chest](#adv_mages_chest) | 14 | 0 | 1 | 1 | 0 | 0 |
| [adv_object_model](#adv_object_model) | 43 | 0 | 1 | 1 | 0 | 0 |
| [adv_prison](#adv_prison) | 10 | 0 | 1 | 1 | 0 | 0 |
| [adv_sea_chest](#adv_sea_chest) | 7 | 0 | 1 | 1 | 0 | 0 |
| [adv_tavern](#adv_tavern) | 4 | 0 | 1 | 0 | 0 | 1 |
| [adv_treasure_chest](#adv_treasure_chest) | 8 | 0 | 1 | 1 | 0 | 0 |
| [adventure_events_mover](#adventure_events_mover) | 9 | 0 | 1 | 1 | 0 | 0 |
| [adventure_events_set_owner](#adventure_events_set_owner) | 7 | 0 | 1 | 0 | 0 | 1 |
| [adventure_sounds](#adventure_sounds) | 16 | 0 | 1 | 1 | 0 | 0 |
| [adventure_spell_effect](#adventure_spell_effect) | 42 | 0 | 1 | 1 | 0 | 0 |
| [army_dialog](#army_dialog) | 18 | 4 | 1 | 0 | 0 | 1 |
| [army_dialog_base](#army_dialog_base) | 42 | 9 | 1 | 1 | 0 | 0 |
| [army_dialog_garrison](#army_dialog_garrison) | 1 | 1 | 1 | 0 | 0 | 1 |
| [army_mover](#army_mover) | 21 | 12 | 1 | 1 | 0 | 0 |
| [attackable_obstacle](#attackable_obstacle) | 13 | 0 | 1 | 1 | 0 | 0 |
| [beastmaster_hut](#beastmaster_hut) | 13 | 0 | 1 | 0 | 0 | 1 |
| [bink_wrapper](#bink_wrapper) | 17 | 1 | 1 | 1 | 0 | 0 |
| [bitmap_group_window](#bitmap_group_window) | 9 | 0 | 1 | 1 | 0 | 0 |
| [bitmap_layer](#bitmap_layer) | 54 | 0 | 1 | 1 | 0 | 0 |
| [carryover_data](#carryover_data) | 20 | 6 | 1 | 1 | 0 | 0 |
| [carryover_hero](#carryover_hero) | 2 | 2 | 1 | 1 | 0 | 0 |
| [castle_gate](#castle_gate) | 21 | 0 | 1 | 0 | 0 | 1 |
| [combat_path_finder](#combat_path_finder) | 6 | 1 | 1 | 1 | 0 | 0 |
| [combat_path_finder_base](#combat_path_finder_base) | 6 | 4 | 1 | 1 | 0 | 0 |
| [compressed_filter](#compressed_filter) | 29 | 1 | 1 | 1 | 0 | 0 |
| [convert_16_bit](#convert_16_bit) | 14 | 0 | 1 | 1 | 0 | 0 |
| [creature_array](#creature_array) | 89 | 1 | 1 | 1 | 0 | 0 |
| [creature_array_window](#creature_array_window) | 49 | 8 | 1 | 1 | 0 | 0 |
| [creature_bank](#creature_bank) | 19 | 3 | 1 | 0 | 0 | 1 |
| [creature_info_window](#creature_info_window) | 14 | 1 | 1 | 1 | 0 | 0 |
| [default_artifacts](#default_artifacts) | 79 | 2 | 1 | 1 | 0 | 0 |
| [dialog_booty](#dialog_booty) | 10 | 1 | 1 | 1 | 0 | 0 |
| [dialog_campaign](#dialog_campaign) | 26 | 7 | 1 | 1 | 0 | 0 |
| [dialog_combat_creature](#dialog_combat_creature) | 8 | 3 | 1 | 1 | 0 | 0 |
| [dialog_file](#dialog_file) | 14 | 4 | 1 | 1 | 0 | 0 |
| [dialog_garrison](#dialog_garrison) | 9 | 4 | 1 | 1 | 0 | 0 |
| [dialog_marketplace](#dialog_marketplace) | 11 | 4 | 1 | 1 | 0 | 0 |
| [dialog_teleporter_entrance](#dialog_teleporter_entrance) | 14 | 3 | 1 | 0 | 0 | 1 |
| [draw_terrain](#draw_terrain) | 16 | 0 | 1 | 1 | 0 | 0 |
| [estimate_outcome](#estimate_outcome) | 1 | 1 | 1 | 1 | 0 | 0 |
| [external_string](#external_string) | 6 | 0 | 1 | 0 | 1 | 0 |
| [font](#font) | 16 | 1 | 1 | 1 | 0 | 0 |
| [game_window](#game_window) | 128 | 1 | 1 | 1 | 0 | 0 |
| [gateway_base](#gateway_base) | 10 | 0 | 1 | 0 | 0 | 1 |
| [get_artifact_damage_modifier](#get_artifact_damage_modifier) | 72 | 0 | 1 | 1 | 0 | 0 |
| [heroes4](#heroes4) | 8 | 0 | 1 | 1 | 0 | 0 |
| [memory_buffer](#memory_buffer) | 25 | 0 | 1 | 0 | 0 | 1 |
| [metatile_map](#metatile_map) | 34 | 0 | 1 | 0 | 0 | 1 |
| [new_map_dialog](#new_map_dialog) | 38 | 21 | 1 | 1 | 0 | 0 |
| [new_map_options_dialog](#new_map_options_dialog) | 20 | 1 | 1 | 1 | 0 | 0 |
| [ownable_garrisonable_adv_object](#ownable_garrisonable_adv_object) | 435 | 9 | 1 | 1 | 0 | 0 |
| [play_combat_animation](#play_combat_animation) | 2 | 1 | 1 | 1 | 0 | 0 |
| [play_combat_flight](#play_combat_flight) | 5 | 1 | 1 | 1 | 0 | 0 |
| [random_town](#random_town) | 3 | 0 | 1 | 1 | 0 | 0 |
| [run_combat](#run_combat) | 1 | 1 | 1 | 0 | 0 | 1 |
| [sanctuary](#sanctuary) | 23 | 4 | 1 | 0 | 0 | 1 |
| [scale_bitmap](#scale_bitmap) | 5 | 0 | 1 | 1 | 0 | 0 |
| [score_computer](#score_computer) | 5 | 0 | 1 | 1 | 0 | 0 |
| [script_change_owner](#script_change_owner) | 9 | 0 | 1 | 1 | 0 | 0 |
| [script_creature_action](#script_creature_action) | 8 | 6 | 1 | 1 | 0 | 0 |
| [script_display_text](#script_display_text) | 4 | 4 | 1 | 1 | 0 | 0 |
| [script_targeting](#script_targeting) | 9 | 0 | 1 | 1 | 0 | 0 |
| [skill_choice_dialog](#skill_choice_dialog) | 4 | 0 | 1 | 1 | 0 | 0 |
| [sorted_clip_list](#sorted_clip_list) | 27 | 2 | 1 | 1 | 0 | 0 |
| [split_creatures_dialog](#split_creatures_dialog) | 3 | 1 | 1 | 0 | 0 | 1 |
| [stationary_combat_object](#stationary_combat_object) | 29 | 7 | 1 | 1 | 0 | 0 |
| [summon_obstacle](#summon_obstacle) | 13 | 1 | 1 | 1 | 0 | 0 |
| [town_list_window](#town_list_window) | 18 | 0 | 1 | 1 | 0 | 0 |
| [transition_calculator](#transition_calculator) | 69 | 0 | 1 | 1 | 0 | 0 |
| [transition_mask](#transition_mask) | 16 | 0 | 1 | 1 | 0 | 0 |
| [turn_duration_timer](#turn_duration_timer) | 0 | 1 | 1 | 1 | 0 | 0 |

## Functions that we lack

- `bitset<188>::operator[](unsigned int) const` in adv_shrine: every function of the file has the size and the calls of 2002, so the map does not tell which place needed it
- `t_counted_ptr<t_caravan>::get() const` in adventure_ai: one of the places that hand a caravan on as a pointer says get(), the others leave the conversion to the compiler; the same code and the same length, so the map does not tell which
- `t_random_number_generator::t_random_number_generator(long)` in adventure_map: the place that had it is not known
- `t_artifact_set::t_artifact_set(bitset<232> const &)` in adventure_map: the place that had it is not known
- `t_abstract_function_1<void, t_adventure_event_base *>::t_abstract_function_1<void, t_adventure_event_base *>()` in adventure_map: the place that had it is not known
- `t_counted_const_ptr<t_combat_creature>::operator*() const` in combat_creature: the variable or member of this type is not known
- `alpha_1(int)` in convert_16_bit: not in the map: nobody calls it. .bss of Complete, 2.2 and two 3.0 has g_alpha_16th_mask as the first use behind the shifted masks. tried 26 December 2026: alpha_1 `(color & g_alpha_16th_mask) >> 4`, alpha_2 and a function with the three shifted masks, in this order in front of alpha_4 in convert_16_bit.h: all 21 variables lie as in the original and the 8 functions stay exact. The name follows the row alpha_4, alpha_8, which 2002 has. untried: the other 32 units that read the header
- `alpha_2(int)` in convert_16_bit: the same with g_alpha_8th_mask and `>> 3`, behind alpha_1 and in front of alpha_4
- `a function that uses g_blue_, then g_green_, then g_red_16_bit_mask_shifted` in convert_16_bit: not in the map: nobody calls it. It stands behind blue_channel and in front of alpha_1. Neither its name nor its body is known. tried 26 December 2026: `((((color & g_blue_16_bit_mask) * alpha) & g_blue_16_bit_mask_shifted) \| ... green ... \| ... red ...) >> 4`, which gives the order; so does any body that uses the three in this order. untried: whether it is an older alpha_blend16, color by color

## adventure_frame

- **tried** `t_adventure_frame::do_end_turn(bool)`<br>adventure_frame.cpp; 0x489 bytes, there 0x219; 60 calls, there 43; other parameters in 2002; ?, signature, class, frame; unchanged in: 2.2<br>tried 2026-12-25: compiled as one loop for all players: end of the turn, both selections cleared, update, next player; a computer plays and saves, a human gets the view, the turn and the saved game: all 43 calls at the same places, the function 2 bytes longer behind the last one; network, replay, timer and the test for retiring are Complete's; untried: none
- **tried** `t_adventure_frame::menu_click(int)`<br>adventure_frame.cpp; 0x6ae bytes, there 0x5db; 76 calls, there 69; frame, class, ?, registers, signature, class and frame; unchanged in: -<br>read again 26 December: is_network as a local is proven by both compilers, which refuse the call in the condition; untried: none
- **tried** `t_adventure_frame::new_campaign()`<br>adventure_frame.cpp; 0x206 bytes, there 0x133; 21 calls, there 17; ?, signature, registers; unchanged in: -<br>tried 2026-12-25: 2002 starts the campaign here: get_installed_expansion, the menu with the campaigns and new_expansion_campaign are Complete's; compiled with a counted pointer to the map that start_new_campaign fills, then start_new_game as in new_scenario: everything equal but for the copy of the pointer for start_new_game, which 2002 does not make (one call, 17 bytes); untried: none
- **tried** `t_adventure_frame::autosave_game()`<br>adventure_frame.cpp; 0x48a bytes, there 0x49e; 65 calls, there 64; frame, signature, ?; unchanged in: 2.2<br>tried 2026-12-25: compiled with a plain pointer to the saved combat for write: 64 calls each; what is left is the frame alone: directory, this_turn and last_turn lie beyond 0x80 in 2002 (3 bytes at each use) and old_file too (three uses, 9 bytes, in one statement); untried: none
- **tried** `t_adventure_frame::do_end_game_dialogs()`<br>adventure_frame.cpp; 0x3f5 bytes, there 0x449; 49 calls, there 54; ?, signature, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: compiled with the session as local pointer and as third argument of the new frame: 54 calls each; what is left is the frame alone: scores lies nearer (-3) and the map beyond 0x80 (3 at each of its uses); untried: none
- **tried** `write_saved_game(t_window *, t_adventure_map *, t_saved_combat *)`<br>adventure_frame.cpp; 0x47f bytes, there 0x488; 52 calls, there 51; frame, signature, ?; unchanged in: 2.2<br>tried 2026-12-25: compiled with a plain pointer to the saved combat for write and ok_dialog without its fourth argument: 51 calls each; what is left is the frame alone: file_name and text lie beyond 0x80 in 2002 (3 bytes at each use, eleven places); untried: none
- **tried** `t_adventure_frame::process_arriving_caravans_generate_external_armies(t_town_list &, int &, t_town_list &, int &, std::list<t_counted_ptr<t_army> > &)`<br>adventure_frame.cpp; 0x481 bytes, there 0x47e; 55 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: form of 2002 up to the armies outside: the assert was lost; open: the places of the flags on the stack; compiled: the 55 calls agree, left one difference of 3 bytes, a place in the frame; untried: none
- **ideas** `t_adventure_frame::evaluate_victory_condition()`<br>adventure_frame.cpp; 0xe29 bytes, there 0x92e; 186 calls, there 126; signature, ?; unchanged in: 2.2<br>26 December: with an i of its own in each loop Complete and the Chinese edition get other code; j may stand in its loops, and i behind text. untried: a variable beside them that nothing reads, for the place that 2002 has there
- **ideas** `t_adventure_frame::set_resolution(int)`<br>adventure_frame.cpp; 0x26f7 bytes, there 0x254d; 402 calls, there 369; frame, class, ?, registers, signature; unchanged in: -<br>tried 2026-12-25: not compiled in the form of 2002: read by order of the calls only. The scroll window for the day, the timer, the handler of the army window and the last loop over the windows are of Complete; 2002 fetches the bitmaps with two calls instead of three for each of the three sizes and copies the icons in a loop of its own at the beginning. untried: the function without the four parts of Complete, then the bitmaps through a bitmap cache of one call
- **ideas** `t_adventure_frame::key_down(t_key_event)`<br>adventure_frame.cpp; 0xef3 bytes, there 0xaf1; 179 calls, there 142; ?, signature, frame, registers; unchanged in: 2.2<br>tried 2026-12-25: without the chat and the replay 142 calls each. Left: at the head 10 bytes less in front of the first call and 9 more behind it (2002 tests a flag and calls a function with a truth value there; its name is not known); 2 bytes at select_town are its second argument, and the test for a network game at the cheats is of Complete. untried: the candidates for that function with a truth value (show_all and the like)
- **ideas** `t_adventure_frame::net_async_drop_player(unsigned long)`<br>adventure_frame.cpp; 0xb5 bytes, there 0x273; 7 calls, there 34; ?; unchanged in: no address<br>tried 2026-12-25: not compiled in the form of 2002: 34 calls, 7 of ours; it looks for the player through the session and tells the others in a message of its own. untried: the loop over the players with *m_map->get_players()[i], which gives the 15 7 7 of the distances there
- **ideas** `t_adventure_frame::t_adventure_frame(t_adventure_map *, t_window *)`<br>adventure_frame.cpp; 0x7dd bytes, there 0x651; 94 calls, there 74; other parameters in 2002; frame, ?, registers; clue: local; unchanged in: 2.2<br>tried 2026-12-25: the members and base classes of Complete taken out, the network session as third argument. Left: 16 bytes in front of the assignment of m_path_finder, 7 less and one call of 5 bytes at move_memory_window_to_front, 13 behind the animated cursor window. untried: the 5 bytes as a plain function without arguments (a call and nothing else), the 16 as a session that is kept like in the main menu
- **ideas** `t_adventure_frame::dig()`<br>adventure_frame.cpp; 0x796 bytes, there 0x694; 100 calls, there 89; ?, frame; unchanged in: -<br>tried 2026-12-25: with the two skill cheats in front of their users and without their declarations dig loses mov esi, [esp+0x24] at +0x5dc (99.98); with either declaration it is exact, so the file is short of one name in front of dig; untried: a name, type or header that 2002 has there and we lack. from the question about the movement on every distance is that of 2002, with the calls through the army; the test for can_act and everything behind the last dialog (end of the game, continuous events) are Complete's; in front, 2002 has another call (35 bytes) between get_selected_army and get_position
- **ideas** `t_adventure_frame::replay_turn()`<br>adventure_frame.cpp; 0x316 bytes, there 0x26b; 33 calls, there 29; ?, registers, frame, signature; unchanged in: 2.2<br>tried 2026-12-25: the test for can_act is of Complete; behind the test of m_replay_map 2002 makes the replay from the list of the events, and this part (250 bytes) is not compiled. untried: one test for replaying and a playback at its head, as replay_turn_finish has it in 2002
- **ideas** `t_adventure_frame::net_send_full_update(unsigned long, bool)`<br>adventure_frame.cpp; 0x35e bytes, there 0x3aa; 38 calls; other parameters in 2002; frame, ?, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: not compiled in the form of 2002, which sends the map with its own message structure (with its size) through the session; read by order of the calls only. untried: the send functions of main_menu in their form of 2002 (the session is known there) as a model
- **ideas** `t_adventure_frame::net_map_replace(t_counted_ptr<t_network_message>)`<br>adventure_frame.cpp; 0x25e bytes, there 0x1f7; 37 calls, there 26; other parameters in 2002; ?, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: not compiled in the form of 2002, which reads the map from its own message structure and knows no session change here; read by order of the calls only. untried: read_network_game with a pointer and a length, as main_menu has it in 2002
- **ideas** `t_adventure_frame::net_drop(const char *)`<br>adventure_frame.cpp; 0x105 bytes, there 0x103; 12 calls; signature, ?, frame; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: the calls of 2002 named by their lengths first, then the places in the frame
- **ideas** `t_adventure_frame::process_arriving_caravans()`<br>adventure_frame.cpp; 0x116b bytes, there 0x1163; 200 calls; frame, signature; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: only places of locals in the frame differ: compute which locals lie near and far in 2002, then try their names and scopes
- **ideas** `t_adventure_frame::set_army_mode(bool)`<br>adventure_frame.cpp; 0x21b bytes, there 0x226; 29 calls, there 30; ?; unchanged in: offsets in 1.1 and 2.2<br>tried 2026-12-25: get_creatures() of the army is of 2002. 11 bytes more there: a member function of the window without arguments is the first statement, its answer is not kept (8 bytes), and one local of 4 bytes more (3 bytes in the prologue). untried: close_modal_dialog() and the other functions of that kind, which cannot be told apart by size
- **ideas** `t_adventure_frame::select_army(t_army *)`<br>adventure_frame.cpp; 0x395 bytes, there 0x38d; 46 calls, there 45; ?; unchanged in: 2.2<br>read 2026-12-25: Retail bug: select_army(0) does nothing while a town is selected; the army of the player before stays in a hot seat game; untried: every form
- **ideas** `t_adventure_frame::key_up(t_key_event)`<br>adventure_frame.cpp; 0xb3 bytes, there 0xb5; 5 calls; ?; unchanged in: -<br>tried 2026-12-25: each with 5 calls: an empty else, a while with break, the reset inside the condition, the early return, one variable for the answer; 2002 has 2 bytes more, a short jump, between move_selected_army and the return. untried: a switch over the key with one case, a condition of two parts of which the release drops one

## battlefield

- **tried** `t_battlefield::initialize(int)`<br>battlefield.cpp; 0x9d5 bytes, there 0x8f1; 70 calls, there 67; other parameters in 2002; ?, frame, registers; unchanged in: -<br>tried 2026-12-25: compiled without the random generator with the three bools behind it, the sanctuary, m_lost_remote_player and m_next_stationary_object_id: equal but for 10 bytes behind the loop, one bool member more set there, not known which; untried: none
- **tried** `t_battlefield::choose_action()`<br>battlefield.cpp; 0x3aa bytes, there 0x2e0; 41 calls, there 32; ?, registers; unchanged in: offsets in 2.2<br>tried 2026-12-25: compiled without the network, the shading, the cursor and paint_windows: equal from is_remote_controlled on; left: eleven calls of the old network code in front of it; untried: none
- **tried** `t_battlefield::begin_melee_attack(t_combat_creature &, t_attackable_object &, bool, bool)`<br>battlefield.cpp; 0x512 bytes, there 0x4c5; 49 calls, there 45; ?, frame, signature; unchanged in: -<br>tried 2026-12-25: compiled without the arc breath, with one multi_attack, two bools for the abilities and 22 bytes in front of the first assertion (`if (can_flinch) m_target_has_struck = false;` fits, not proven): equal but for 9 bytes in front of get_direction, where a temporary lies beyond 0x80: one local of 4 bytes more there, not known which; untried: none
- **tried** `t_battlefield::begin_spell(const t_combat_creature *)`<br>battlefield.cpp; 0x48f bytes, there 0x431; 57 calls, there 53; ?, frame; unchanged in: -<br>tried 2026-12-25: compiled without the remote casting: equal but for 3 bytes at the copy of m_end_animation_handler, whose place lies beyond 0x80 there: one local of 4 bytes more that has no code, not known which; untried: none
- **tried** `t_battlefield::set_auto_combat(bool, bool)`<br>battlefield.cpp; 0x11f bytes, there 0x17f; 9 calls, there 14; ?; unchanged in: offsets in 2.2<br>tried 2026-12-25: compiled with get_player(side) and its is_local() for the window's is_remote(side), and with m_combat_window->process_action_messages() in front of m_state if the player is local: length and calls equal but for one byte that changes sides (55 3a, 2002 56 39); the text of the two assertions is not known; untried: none
- **tried** `t_battlefield::begin_move(const t_map_point_2d &, t_handler_1<t_combat_creature &>)`<br>battlefield.cpp; 0x148 bytes, there 0x145; 14 calls; signature; unchanged in: -<br>tried 2026-12-25: 2002 hands the destination on by reference; compiled so: 14 calls, left 3 bytes, the place of the temporary message in the frame; untried: none
- **tried** `t_battlefield::get_placement_points(const t_map_point_2d &, t_combat_creature &, int)`<br>battlefield.cpp; 0x2e7 bytes, there 0x2e8; 32 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: compiled: 32 calls, left 1 byte, another register for the flag of the returned list; untried: none
- **ideas** `t_battlefield::t_battlefield(t_combat_context &, const t_screen_point &, t_battlefield_terrain_map &, t_combat_window *, const std::vector<t_cached_ptr<t_battlefield_preset_map_in_game> > &, bool, const t_combat_escape_data *, int)`<br>battlefield.cpp; 0x6b3 bytes, there 0x8cd; 76 calls, there 102; other parameters in 2002; ?, frame, registers, signature; clue: assertion; unchanged in: offsets in 2.2<br>read 2026-12-25: 2002 has one constructor for both; read: the limits of the magic dampener stand twice in the file and are no function of the game's, get_castle(town) is called; untried: every form
- **ideas** `t_battlefield::get_multi_attack_targets(const t_combat_creature &, const t_attackable_object &, const t_attack_angle &, bool, bool) const`<br>battlefield.cpp; 0x65 bytes, there 0x2bd; 3 calls, there 26; other parameters in 2002; ?; unchanged in: -<br>read 2026-12-25: end_combat: creature outside of the loops, armies and players as locals; untried: every form
- **ideas** `t_battlefield::missile_strike(t_counted_ptr<t_combat_creature>, t_map_point_2d, t_missile_strike_data)`<br>battlefield.cpp; 0x48f bytes, there 0x2a9; 51 calls, there 34; ?, frame; unchanged in: -<br>tried 2026-12-25: target++ 95.54 in Complete; untried: more of 2002's body around the switch that Complete put in, 7 to 24 tuples
- **ideas** `t_battlefield::end_combat()`<br>battlefield.cpp; 0x72f bytes, there 0x591; 88 calls, there 74; ?, class, frame, signature, registers; unchanged in: offsets in 2.2<br>tried 2026-12-25: one i for both loops 99.83, one address with its two registers the other way round; a reference to the battlefield, the text or the place outside of the loop do not change it; untried: a name of another length for i or the armies
- **ideas** `t_battlefield::can_retreat(bool, std::string *) const`<br>battlefield.cpp; 0x462 bytes, there 0x408; 44 calls; ?; unchanged in: offsets in 2.2<br>not looked at 2026-12-25; untried: the whole body of 2002 with the garrison of the context, the town, the hero and find_nearest_town
- **ideas** `t_battlefield::can_surrender(bool, std::string *) const`<br>battlefield.cpp; 0x415 bytes, there 0x3e8; 38 calls, there 42; ?, registers, frame; clue: constant; unchanged in: -<br>not looked at 2026-12-25; untried: the whole body of 2002, as in can_retreat
- **ideas** `t_battlefield::t_battlefield(t_creature_array *, t_creature_array *, const t_combat_escape_data &, int)`<br>battlefield.cpp; 0x468 bytes, there 0x3ee; 56 calls, there 50; other parameters in 2002; ?, signature; unchanged in: offsets in 2.2<br>read 2026-12-25: end_combat: creature outside of the loops, armies and players as locals; untried: every form
- **ideas** `t_battlefield::get_area_targets(const t_map_point_2d &, int, bool) const`<br>battlefield.cpp; 0x20b bytes, there 0x1d4; 20 calls, there 21; other parameters in 2002; ?, registers; unchanged in: -<br>read 2026-12-25: end_combat: creature outside of the loops, armies and players as locals; untried: every form
- **ideas** `t_battlefield::get_breath_targets(const t_combat_creature &, const t_attackable_object &, const t_map_point_2d &, const t_map_point_2d &, bool) const`<br>battlefield.cpp; 0x505 bytes, there 0x4be; 47 calls, there 46; frame, ?, registers; unchanged in: -<br>not looked at 2026-12-25; untried: names for the point in front of sign_of
- **ideas** `t_battlefield::get_melee_cursor(t_screen_point, t_attackable_object *, std::string &)`<br>battlefield.cpp; 0x358 bytes, there 0x345; 33 calls, there 32; ?, registers; unchanged in: -<br>not looked at 2026-12-25; untried: the index of the cursor in a local, or a table with two indices
- **ideas** `t_battlefield::raw_cell_hit_test(const t_point_2d<t_rational<int> > &, t_map_point_2d &) const`<br>battlefield.cpp; 0x522 bytes, there 0x523; 52 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: 26 orders of the last statements; the terrain below and the row first, is_left and the corner behind the distance is one byte from 2002 (97.81 in Complete), no order is equal; untried: other types for the distance and the corner
- **ideas** `t_battlefield::set_drawing_order(t_abstract_combat_object &)`<br>battlefield.cpp; 0x1f3 bytes, there 0x1ff; 27 calls; frame; clue: param; unchanged in: offsets in 1.1 and offsets in 2.2<br>tried 2026-12-25: place-- and place++ behind in the two loops 87.58 in Complete, with one int that nobody reads equal to 2002; its own cost moved by -90 to +60 changes no copy, so no missing statement explains it; untried: the postfix steps together with another way to compare the two objects
- **ideas** `t_battlefield::select_next_creature()`<br>battlefield.cpp; 0x3ff bytes, there 0x407; 50 calls; ?; unchanged in: offsets in 2.2<br>not compiled again 2026-12-25; untried: names for the two bools from the version of 1.0
- **ideas** `t_battlefield::add_damage_text(const t_combat_creature &, int, int)`<br>battlefield.cpp; 0x486 bytes, there 0x48d; 45 calls; ?; clue: constant; unchanged in: offsets in 2.2<br>not compiled again 2026-12-25; untried: which local is set to 0 behind the first text window (a width or an offset of the second text)

## adventure_ai

- **tried** `t_creature_purchaser::go_shopping(t_town &, t_creature_array &, t_creature_array *, bool)`<br>adventure_ai.cpp; 0x1a8 bytes, there 0x126; 15 calls, there 12; frame, ?; unchanged in: 2.2<br>read 2026-12-25: the loop of 2002: value is declared in front with 0, do ... while (value > 0); the first distance behind the purchase is right. The three update_state are Complete's; untried: none
- **ideas** `t_adventure_ai::select_wandering_destination(t_army &, int, int, bool, bool, int &)`<br>adventure_ai.cpp; 0xef6 bytes, there 0xf27; 93 calls, there 94; ?, frame, registers, signature; clue: assertion, rows; unchanged in: -<br>not looked at again 2026-12-25; untried: the condition of the assertion behind enemy_player (8 bytes), and the loop over the directions with one continue less (-5)
- **ideas** `t_adventure_ai::consider_town_caravans(t_town_list &)`<br>adventure_ai.cpp; 0x639 bytes, there 0x62f; 67 calls, there 65; frame, class, ?; unchanged in: -<br>tried 2026-12-25: nothing new; the program of January 2003 was read beside it, only update_state() differs. untried: other names for path_finder by its place in the frame (it stands near, everything else far); the places come from the order of the names' hash
- **ideas** `t_adventure_ai::process_guarding_army(t_army &)`<br>adventure_ai.cpp; 0x96c bytes, there 0x978; 84 calls, there 85; frame, signature, ?; clue: local; unchanged in: 2.2<br>tried 2026-12-25: read beside 1.0, 1.1 and 1.x: all three are our code but for the third argument of request_player. iter++ in the first loop is exact but wrong: 2002 has 15 bytes there, which ++iter takes when iter lies near in the frame; an assertion in front of the question for is_attacking has the length of a call there. untried: a function of two arguments whose result is tested, compiled for each function of the map and of the player that fits (the call stands in front of request_player)
- **ideas** `t_adventure_ai::consider_dwelling_caravan(t_counted_ptr<t_adv_dwelling>, t_town_list &)`<br>adventure_ai.cpp; 0x634 bytes, there 0x5f1; 66 calls; frame, class, ?; unchanged in: 2.2<br>tried 2026-12-25: nothing new. untried: the same name for path_finder as in consider_town_caravans, by its place in the frame
- **ideas** `get_town_production_options(const t_town *, std::vector<t_production_option> &, int, bool, bool)`<br>adventure_ai.cpp; 0x260 bytes, there 0x23a; 18 calls, there 16; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-25: without the discount, which is Complete's: int count = 0 and a copy of has_building in front of the question for it: equal to 2002, and both exact in Complete. The 14 bytes are two times 7, as two locals set to a number have; count = 0 is a natural first, the second is not known, so neither is put in. untried: a second int = 0 or const int inside the block
- **ideas** `t_adventure_ai::do_turn(t_adventure_frame *)`<br>adventure_ai.cpp; 0x5f4 bytes, there 0x5fd; 62 calls, there 61; frame, ?, registers; unchanged in: -<br>not looked at again 2026-12-25; untried: the fourth call (2d)
- **ideas** `t_creature_purchaser::calculate_dwelling_purchase_options(const t_adv_dwelling &)`<br>adventure_ai.cpp; 0x17c bytes, there 0x146; 14 calls, there 12; ?; unchanged in: 2.2<br>not looked at again 2026-12-25: compile it without the discount and with the members of 2002 before the word equal; untried: every form
- **ideas** `request_player(t_adventure_map &, const t_player *, bool)`<br>adventure_ai.cpp; 0x1bc bytes, there 0x1df; 26 calls, there 28; other parameters in 2002; ?, signature, frame; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: the 1.x program of January 2003 beside it, which may have the old beginning as code
- **ideas** `t_adventure_ai::calculate_threat()`<br>adventure_ai.cpp; 0x6ba bytes, there 0x6d9; 69 calls, there 71; ?; unchanged in: 2.2<br>tried 2026-12-25: all changes of one statement (nested ifs, unread locals, names for parts, copies): only an unread t_adv_map_point in front of the finder comes nearer (19 of 68 bytes), and it leaves the two calls open. untried: the two calls at the start as a getter of m_army or m_player whose answer is kept and a getter of that answer, both unread, tried for all pairs of the right length
- **ideas** `t_ai_army_builder::merge_with_existing_data(const t_creature_stack &)`<br>adventure_ai.cpp; 0x1f5 bytes, there 0x204; 22 calls; ?; unchanged in: offsets in 1.1 and 2.2<br>tried 2026-12-25: all changes of one statement; an unread int = 0 at the start takes 7 of the 18 bytes, 11 are left. untried: a bool, a bool and that int; five unread numbers in the frame
- **ideas** `t_adventure_ai::calculate_value_of_location(const t_adv_map_point &)`<br>adventure_ai.cpp; 0x21c bytes, there 0x213; 15 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: the product returned at once, in six orders of its three parts: each equal to 2002, but none exact, Complete loads move_cost at another place; value *= k_value_scale and the quotient returned: 6 bytes more than 2002; one change more on the equal form (about 60 kinds: nested ifs, turned sides, names for parts, unread locals): none exact. The first release and 1.1 have our release code, so both forms lie hidden behind one text. untried: two changes at once on the equal form; a float of its own for move_cost
- **ideas** `t_adventure_ai::get_product_value(t_town *, t_town_building)`<br>adventure_ai.cpp; 0x1f1 bytes, there 0x1f7; 12 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: a local for m_player in the treasury: 12 bytes, 6 are needed; all changes of one statement by the search tool: nothing nearer. All old releases have our code, so release drops what is missing. untried: a double for the product before it is added; result = result + the product
- **never** `bound_handler(?adventure_ai::t_recruitment_discount_scanner &, void (__thiscall ?adventure_ai::t_recruitment_discount_scanner::*)(t_adv_map_point const &, t_adv_map_point const &, bool &))`<br>adventure_ai, file not known; 0xa6 bytes, there 0xc0; 4 calls; other parameters in 2002; ?; unchanged in: 2.2

## adventure_map

- **tried** `t_adventure_map::get_or_add_player_number(t_player_color)`<br>adventure_map.cpp; 0x207 bytes, there 0x1f9; 25 calls; frame, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: the prologue: any local that nobody reads, of 4 bytes or more, gives the 11 bytes less and the 1 more, because the frame passes 9 places there. Name, type and use are lost, so it is not in the source. All 25 calls are accounted for, so it is no object with a constructor; untried: none
- **ideas** `t_adventure_map::build_carry_out_data()`<br>adventure_map.cpp; 0x68 bytes, there 0x4fd; 4 calls, there 58; ?; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: the program of January 2003 beside it, which should have the two passes of 2002 as code
- **ideas** `t_adventure_map::write(std::streambuf &, t_progress_handler *, t_counted_ptr<t_saved_combat>)`<br>adventure_map.cpp; 0x10e7 bytes, there 0xd37; 181 calls, there 132; other parameters in 2002; ?, frame, class, registers; unchanged in: -<br>not looked at again 2026-12-25; untried: another name for point, by its place in the frame
- **ideas** `t_adventure_map::read(std::streambuf &, t_progress_handler *, const t_network_player_map *)`<br>adventure_map.cpp; 0x121f bytes, there 0x1022; 151 calls, there 142; other parameters in 2002; frame, signature, ?, class and frame; clue: local, param; unchanged in: -<br>not looked at again 2026-12-25; untried: another name for i or for a local in front of it, as the filter called stream in create_replay_map; that would explain the 18 bytes
- **ideas** `t_adventure_map::read_from_map(std::streambuf &, const t_campaign_file_ref &, int, bool, bool, t_progress_handler *, const t_player_setup *, t_difficulty, int, t_counted_const_ptr<t_carryover_data>, bool, bool)`<br>adventure_map.cpp; 0xcff bytes, there 0xbde; 117 calls, there 108; other parameters in 2002; ?, class, signature; unchanged in: -<br>tried 2026-12-25: nothing new. untried: another name for a local, as in create_replay_map, to bring the counter below 0x80. The copy without the parts of Complete was not kept, it has to be made again first
- **ideas** `t_adventure_map::choose_next_month_creature()`<br>adventure_map.cpp; 0x8af bytes, there 0x8c0; 99 calls, there 97; frame, ?; unchanged in: -<br>exact with Service Pack 5 since music.h no longer reads sound.h, but not with the compiler of the Chinese edition (99.84), so the number of declarations in front of it is not yet that of the original: both agree with 11 to 14, 39 to 42 or 48 more than now, modulo 64. Two loads change places by that number alone, and it names no header. The five functions of artifact_props.h that nobody calls were looked at first and are not the cause; untried: total, creatures, value and result in a scope of their own, and names by the buckets of docs/matching/README.md
- **ideas** `t_adventure_map::update_event_buffer()`<br>adventure_map.cpp; 0x190 bytes, there 0x151; 23 calls, there 18; other parameters in 2002; ?, registers; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: the program of January 2003 beside it, which should have the algorithm of 2002 as code
- **ideas** `t_adventure_map::attach_event_to_adventure_map(t_adventure_object *, t_adventure_event_base *)`<br>adventure_map.cpp; 0xfe bytes, there 0x12f; 10 calls, there 11; ?; unchanged in: 2.2<br>tried 2026-12-25: a program of January 2003 (0x4cf390) has event->set_handler(bound_handler(*this, &t_adventure_map::adventure_event_finished)) here, as read_replay_events of 2002 has. Compiled so, without is_valid() and send_event(), which are of Complete, and with if (event == 0) return; or the same with object behind the assertion: all 11 calls at their distances. Left: the frame is two places or more larger (11 bytes less at the start, 1 more at the end) that nobody reads; one int is not enough. Not equal: the handler as a local, the pointer to the member as a local, the map as a reference. untried: a local of 8 bytes or more
- **ideas** `t_adventure_map::record_update_event(t_adventure_object *, bool)`<br>adventure_map.cpp; 0x22e bytes, there 0x207; 22 calls, there 19; other parameters in 2002; ?, signature; clue: constant; unchanged in: 2.2<br>read 2026-12-25: exact with both, not in 2002; no helper stands expanded in it; untried: every form

## combat_window

- **tried** `place_army(t_battlefield &, t_creature_array &, t_formation_type, t_player_color, bool)`<br>combat_window.cpp; 0x548 bytes, there 0x4d8; 64 calls, there 56; other parameters in 2002; signature, frame, ?; unchanged in: -<br>tried 2026-12-25: compiled without t_cast_once_visitor and with the color given to t_combat_creature: all 56 calls, left 3 bytes: one temporary lies 4 bytes further from EBP, so 2002 has one more unused local; untried: none
- **tried** `auto_arrange(t_creature_array &, const t_creature_array &)`<br>combat_window.cpp; 0x772 bytes, there 0x773; 48 calls; ?; unchanged in: 2.2<br>read 2026-12-25: all 48 calls at the distances of 2002 but for one byte, another register in row_stack_counts[back_row]--; the names old_army, row_stack_counts and own_stacks are chosen by the places of 2002 in the frame, not proven; untried: none
- **ideas** `t_combat_window::t_combat_window(t_combat_context *, t_window *, const t_combat_escape_data *, int)`<br>combat_window.cpp; 0x2b7 bytes, there 0x183; 32 calls, there 17; other parameters in 2002; ?; unchanged in: 2.2<br>read 2026-12-25: 2002's constructor (0x183); the escape data, the seed, the creators, the town and the grid are Complete's; untried: every form
- **ideas** `t_combat_window::quit()`<br>combat_window.cpp; 0x58 bytes, there 0xb1; 6 calls, there 11; ?; unchanged in: no address<br>not looked at 2026-12-25; untried: the five calls as a test of the network session
- **ideas** `get_terrain_weights(const t_adventure_map &, int *, const t_level_map_point_2d &, const t_map_point_2d &)`<br>combat_window.cpp; 0x23c bytes, there 0x26c; 21 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: nothing compiled, 1.0 and Complete compared by eye; untried: a size of the array as a local in front of memset, the shift through a local of its own
- **ideas** `get_alternate_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: nothing compiled; untried: two early returns of a constant in front of memset, or a table filled by hand
- **ideas** `get_preferred_texture(t_terrain_type)`<br>combat_window.cpp; 0x72 bytes, there 0x86; 2 calls; ?; unchanged in: no address<br>tried 2026-12-25: nothing compiled; untried: as get_alternate_texture
- **ideas** `get_terrain(const t_adventure_map &, const t_level_map_point_2d &)`<br>combat_window.cpp; 0x20b bytes, there 0x212; 14 calls; ?; clue: constant; unchanged in: no address<br>read 2026-12-25: equal to 2002; untried: every form

## town

- **ideas** `t_town::free_prisoners()`<br>town.cpp; 0xa6f bytes, there 0x9e1; 115 calls, there 104; frame, ?; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: the names of the seven locals by their place in the frame; it changes nothing in the game; compiled before: compiled with a plain pointer to the adjacent armies (the owned pointer is Complete's): 104 calls each; seven locals lie on the other side of 0x80; left: +2 at the second replacer, -3 at get_adjacent_armies, +1 at the size behind it, -3 at can_add_hero of the army, +1 where the hero is given to the freed ones
- **ideas** `t_town::initialize(t_adventure_map &)`<br>town.cpp; 0x1a2 bytes, there 0x21c; 22 calls, there 28; ?; unchanged in: 2.2<br>tried 2026-12-25: the 1.x of January 2003 read (0x805b40): it has none of the seven calls of 2002 either. So they were a block of the debug build only, or were taken out before; untried: a check of the spells or skills in #ifdef _DEBUG; compiled before: remove_mage_guilds is Complete's (8 bytes); 2002 has seven calls more between the reset and update_spells, which Complete, the 1.1 of July 2002 and the Mac do not have; the first asks a member of the town at 0x80 or higher; the rest as in 2002
- **ideas** `t_town::display_growth_breakdown_window(t_town_building, t_window *)`<br>town.cpp; 0xd03 bytes, there 0xcae; 115 calls, there 113; frame, ?; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: 2002 divides by k_population_scale (five times, put in, exact with both). tried 25 December: other names for the locals only by hand; untried: the names by their place in the frame (hash of the name), which changes nothing in the game
- **ideas** `t_town::set_owner(int)`<br>town.cpp; 0x149 bytes, there 0x120; 13 calls, there 11; frame, ?, class; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: which virtual functions in front of process_timed_events came with Complete; one or more must have, since its place in the table passes 0x80 only in Complete; compiled before: compiled without the test for a local player and its local for the map: 11 calls each; left: 3 bytes less at the virtual process_timed_events, whose place in the table lies below 0x80 in 2002
- **ideas** `t_town::t_town()`<br>town.cpp; 0x200 bytes, there 0x21f; 13 calls, there 15; ?; unchanged in: no address<br>not looked at again 2026-12-25; untried: two calls of 2002 behind init(), at 8 (a member without arguments, or an inline one) and 0x17; both can be one of the set_start_ functions; compiled before: never called; two calls more behind init() in 2002, unknown (see the comment); the name of the model is from the Mac's texts
- **ideas** `t_town::right_click(const t_mouse_event &, t_adventure_frame *)`<br>town.cpp; 0x4f bytes, there 0x33; 2 calls, there 3; ?; unchanged in: no address<br>tried 2026-12-25: searched in the 1.x of January 2003 for a short function with two calls whose first answer is the argument of the second: none; untried: the slot of the table of t_town in the 1.1; compiled before: 2002 has another body without run_army_info_window: a member function with one argument, and its answer goes to a function of one argument; compiled so: equal, 3 calls. Which functions these are is not known
- **ideas** `t_town::visit_booster(bool, t_army *, t_town_building, t_window *)`<br>town.cpp; 0x688 bytes, there 0x69f; 68 calls; ?, frame; clue: constant, rows; unchanged in: 2.2<br>tried 2026-12-25: the 1.0, the 1.1 and the 1.x of January 2003 have no trace of the two constants; untried: a constant for the 7 days at the stables (k_days_in_week stands there now), which would explain the first of them; nothing explains the second; compiled before: compiled with a constant in a local at the stables and another one in front of the loop over the creatures: equal, 68 calls; they are constants declared in the function or ints that start with a number, their names are not known

## windows_game

- **tried** `WinMain(HINSTANCE, HINSTANCE, LPSTR, int)`<br>windows_game.cpp; 0x343 bytes, there 0x48c; 47 calls, there 58; ?, registers, frame, signature; clue: constant, param; unchanged in: 2.2<br>tried 2026-12-25: compiled with the list of the arguments in the debug form: these 30 calls equal; the mutex and the version are Complete's; left: three strings and a local of more than 100 bytes, two calls behind create_window, the use of both parts of each argument (two calls) and a call in front of DirectDrawCreateEx, not known; untried: none
- **tried** `window_handler(HWND, UINT, WPARAM, LPARAM)`<br>windows_game.cpp; 0x89b bytes, there 0x8a9; 57 calls; ?, registers; unchanged in: 2.2<br>tried 2026-12-25: 2002 hands g_full_screen to set_resolution where the game becomes active in a window and where the display changes, and has a break behind the released keys. Complete has false at both places: with g_full_screen at one of them it is exact, but the program made with the first compiler falls from equal to 89.9; with both: 91; with the break: 86, it has lost it. Compiled with all three, 3 bytes stay behind the last invalidate(), as if one register more or less were used up to there; untried: none
- **tried** `set_resolution(int, int, bool, bool)`<br>windows_game.cpp; 0x39d bytes, there 0x3a5; 22 calls, there 23; ?, registers; unchanged in: 2.2<br>tried 2026-12-25: compiled with a call in front of g_changing_resolutions = true, which stands before get_main_window there: all 23 calls; left: that call, not known, and other registers; the order does not give Complete's code; untried: none
- **tried** `create_back_buffer()`<br>windows_game.cpp; 0x1c8 bytes, there 0x1d0; 12 calls; ?; unchanged in: no address<br>tried 2026-12-25: compiled with a message in the branch of the window: all 12 calls; left: 8 bytes in front of format_string, not known; the text is ours; untried: none
- **tried** `register_window_class(HINSTANCE, const char *, int, int)`<br>windows_game.cpp; 0x1de bytes, there 0x1e2; 16 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: compiled with the message of Windows about the cursor, all 16 calls equal; left: 4 bytes in front of GetLastError, not known; the texts are ours; untried: none
- **ideas** `check_display_mode_bits(DDSURFACEDESC2 *, void *)`<br>windows_game.cpp; 0x111 bytes, there 0x11a; 2 calls; ?; unchanged in: 2.2<br>read 2026-12-25: 2002 has 12 bytes of locals more that no code uses (9 bytes that fill them); everything else equal; untried: every form
- **ideas** `paint_windows()`<br>windows_game.cpp; 0x36f bytes, there 0x377; 23 calls; ?; unchanged in: 2.2<br>read 2026-12-25: left: 8 bytes behind the second Restore, in front of the rect, not known; everything else equal; untried: every form

## hero

- **ideas** `t_hero::check_level(const t_adventure_map &, t_window *, t_adventure_frame *, t_player *)`<br>hero.cpp; 0x89e bytes, there 0x474; 72 calls, there 54; other parameters in 2002; ?, registers, frame, signature; clue: param; unchanged in: 2.2<br>tried 2026-12-25: read beside 2002, which has check_level(map, window, player), 0x474: no message for another computer, no frame, and the text of the highest level inside; not compiled; untried: that function with the three parameters, the network part taken out, and its distances against those of 2002
- **ideas** `t_hero::update_class()`<br>hero.cpp; 0x11a bytes, there 0x598; 10 calls, there 59; other parameters in 2002; ?; unchanged in: 2.2<br>read 2026-12-25: read beside 2002, nothing lost; untried: every form
- **ideas** `t_hero::learn_skill(const t_skill &, t_player *, bool)`<br>hero.cpp; 0x357 bytes, there 0x590; 33 calls, there 63; other parameters in 2002; ?, frame; clue: param; unchanged in: 2.2<br>not looked at 2026-12-25 beside 2002, whose function has other parameters, so `sema shape` calls it absent; 2002 has one learn_skill(skill, bool), 0x590; untried: this body with the bool in place of player and update
- **ideas** `t_hero::accept(t_artifact_effect_visitor &) const`<br>hero.cpp; 0x130 bytes, there 0x7c; 9 calls, there 4; ?; unchanged in: -<br>tried 2026-12-25: Complete has the sets of artifacts. 2002 has no loop: a free function first (22 bytes of arguments), then m_class_ability.accept(), then the result of a third call; untried: that form compiled
- **ideas** `t_hero::preplacement(t_adventure_map &, int, t_player *)`<br>hero.cpp; 0x215 bytes, there 0x25c; 16 calls, there 19; ?, class, frame; unchanged in: 2.2<br>tried 2026-12-25: the assertion as `f() == (m_nobility_town_location != k_nobility_town_position_not_in_use ? 1 : 0)` with a function of the hero that gives an int and is not virtual: all bytes fit; with a bool on both sides +6 and -6, with 0 : -1 one byte too many, with 0 : 1 one too few; which function it is cannot be told, so it stands in a comment. The two last bytes were a return of its own in the branch of the portrait (put in). -3 and -3 are the models, Complete's; untried: functions of the hero that the map of 2002 has and ours lacks
- **ideas** `t_hero::get_sound(t_adv_actor_action_id)`<br>hero.cpp; 0xd4 bytes, there 0xf9; 6 calls, there 7; ?; clue: assertion; unchanged in: 1.1 and 2.2<br>tried 2026-12-25: `if (a member of t_creature_stack that lies within one byte of the start == 0) return sound.get(); return t_creature_stack::get_sound(action);`: equal (with a member of the bonuses in its place). 1.0, 1.1 and Complete have the single return, so it is their change; untried: which member

## main_menu

- **ideas** `t_main_menu::net_host(bool)`<br>main_menu.cpp; 0xe3c bytes, there 0x1f2; 203 calls, there 21; other parameters in 2002; ?; unchanged in: -<br>tried 2026-12-25: nothing compiled, not known. The debug build has net_host() without argument, 21 calls, a session and two messages for the developers. Both else behind a return are proven in Complete: 97.37 without them; untried: that form, with start_host of the session and launch_new_game(session, map)
- **ideas** `t_main_menu::net_join(const std::string &, const t_network_address &, const std::string &)`<br>main_menu.cpp; 0x65c bytes, there 0x4b2; 87 calls, there 53; other parameters in 2002; ?, registers, signature; unchanged in: 2.2<br>tried 2026-12-25: nothing compiled, not known. The debug build has net_join(char const*), a session and no password: two dialogs, each with a text and a title that are plain texts, and two messages for the developers in front. The return at the end is proven by the unwind map: 17 states, 16 without it; untried: that form, with start_join of the session
- **ideas** `launch_new_game(t_counted_ptr<t_adventure_map>)`<br>main_menu.cpp; 0xcc bytes, there 0x1a2; 9 calls, there 24; other parameters in 2002; ?, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: a session as first argument and third of the frame, a loop over the players and net_send_full_update(0) behind `if (session)`: 0x2c in front of that call where 2002 has 0x31 (0x26 without the test, so 11 bytes to explain, and a test of a pointer is 6, of a bool 12); an earlier trial with get_player_ids has all 24 calls. Not known: these 5 bytes, all of it is the text that Complete replaced; untried: temporaries of `new t_adventure_frame` that lie far (3 each) with one shorter statement beside them
- **ideas** `read_network_game(t_window *, unsigned long, std::streambuf &, t_owned_ptr<t_memory_buffer> &)`<br>main_menu.cpp; 0x418 bytes, there 0x412; 45 calls, there 49; other parameters in 2002; frame, ?, signature, registers; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: a t_memory_buffer of its own filled with sputn, map->read in a try, the loop of set_local_player at the end: 41 calls for 49. Equal are the calls up to get_handler and the failure message with its destructors; between them 2002 has 0x18 0x18 0xe in front of the buffer, which fits new char[n] and a t_owned_array (the fourth object with a destructor), then 0x21 0x34 0x16 7 0xd 7, where nothing fits `new t_adventure_map` in a try. Not known: that middle part; untried: the data unpacked into the array first, and a map that is read outside of a try. The stream and the check of the size are Complete's
- **ideas** `t_main_menu::net_start_receive_game(t_counted_ptr<t_network_message>)`<br>main_menu.cpp; 0x2fd bytes, there 0x29c; 47 calls, there 36; other parameters in 2002; ?, frame, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: nothing new; an earlier trial has the dialog, read_network_game and the assignment, then a second message and net_drop(text) if there is no map. Not known: two calls between the dialog and get_parent, 15 bytes in front of the map, three calls behind clear_pending_messages. The debug build takes a pointer and a length, a text that Complete replaced; untried: a t_owned_array for the data as in read_network_game
- **ideas** `launch_saved_game(t_counted_ptr<t_adventure_map>)`<br>main_menu.cpp; 0x10b bytes, there 0x197; 12 calls, there 22; other parameters in 2002; ?, signature, registers; unchanged in: 2.2<br>tried 2026-12-25: nothing of its own, the same 5 bytes in front of net_send_full_update as in launch_new_game are not known; an earlier trial with the session has all 22 calls. It is the text that Complete replaced; untried: what the note of launch_new_game names, for both at once

## spellbook_window

- **tried** `t_spellbook_window::all_spells_click(t_button *)`<br>spellbook_window.cpp; 0x6b bytes, there 0x71; 5 calls; frame; clue: param; unchanged in: offsets in 2.2<br>tried 25 December by the search tool: a third question in the first condition (9 bytes, button != 0 twice) is equal to 2002 and exact in Complete; what it asks is not known, so it is not put in
- **ideas** `t_spellbook_window::create_spell_icons(t_screen_point)`<br>spellbook_window.cpp; 0x10f0 bytes, there 0x10db; 144 calls, there 143; frame, ?, class, registers; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of the locals (18 of them on the other side of 0x80) from the form of the note below
- **ideas** `t_spellbook_window::create_buttons(t_screen_point)`<br>spellbook_window.cpp; 0xff1 bytes, there 0x1030; 119 calls; frame; clue: local, param; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of all locals at once (14 places, all multiples of 3)
- **ideas** `t_spellbook_window::add_artifact(const t_artifact &, t_artifact_slot, int, const t_spell_tester &)`<br>spellbook_window.cpp; 0x289 bytes, there 0x2a9; 25 calls, there 26; ?; clue: assertion; unchanged in: offsets in 1.1 and 2.2<br>tried 2026-12-25: read only; untried: a second message or question in front of the call that lies 15 bytes farther
- **ideas** `t_spellbook_detail_window::set_spell(const t_spellbook_window_data &)`<br>spellbook_window.cpp; 0xb3c bytes, there 0xb4d; 121 calls; frame, signature, ?; unchanged in: offsets in 2.2<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of all locals at once from the form of the note below

## adventure_path_finder

- **tried** `find_enemy(t_adventure_map &, const t_adventure_enemy_marker &, t_adv_map_point, const t_creature_array &, t_direction *)`<br>adventure_path_finder.cpp; 0x216 bytes, there 0x26a; 14 calls, there 20; ?, frame, registers; clue: constant, param; unchanged in: -<br>tried 2026-12-25: compiled with get_direction_offset() and assert(army.X() == marker.get_army()->X()), X an unnamed member function without arguments: the assert, the ramp, the step and the four calls at the end are equal, the && from there. Left: 10 bytes of the prologue (more locals), 4 before is_ramp_open, 36 after the step, where 2002 does not ask for the data again, and three calls (15 35 22) between the first and the last iterator; untried: none
- **tried** `t_adventure_path_finder::check_water(t_path_step &)`<br>adventure_path_finder.cpp; 0x467 bytes, there 0x468; 21 calls, there 22; ?, registers; unchanged in: -<br>tried 2026-12-25: compiled with get_direction_offset() for the table kept in a static pointer (the Chinese edition is exact with it): all 22 calls, 19 distances equal. Left: 19 and 23 bytes between check_trigger and the virtual call, 2 less after the first. With the answer of check_trigger kept as t_adv_object_map_info const* 3 and 7 are left there, so the pointer was probably of a base class; a cast at the call gives 9, the empty trigger asked first 27; 1.0 and 1.x have the code of Complete; untried: none
- **ideas** `t_adventure_path_finder::search_to(const t_adv_map_point *, unsigned int, t_handler_2<const t_adventure_path_point &, bool &>)`<br>adventure_path_finder.cpp; 0xdd9 bytes, there 0xdc7; 78 calls; frame, ?, registers; unchanged in: -<br>read 2026-12-25: all calls equal; in 2002 beyond_limit lies beyond 0x80 and destination_data within it (other names or order of the locals); +2 and -2 around push() and three times -1 are open; untried: every form
- **ideas** `t_adventure_path_finder::push(t_path_step &)`<br>adventure_path_finder.cpp; 0x3bc bytes, there 0x3be; 14 calls; frame, registers; unchanged in: 2.2<br>read 2026-12-25: +2: the second assert of 2002 calls a member function with step.to and 10 bytes more of arguments and compares its result with a member of step beyond 0x80; which one is open, our text is a guess; untried: every form

## army

- **ideas** `t_army::do_charm(t_army *, t_adventure_frame *)`<br>army.cpp; 0xe3e bytes, there 0xc07; 129 calls, there 118; frame, ?; unchanged in: 2.2<br>tried 2026-12-25: charm_resistance *= 2 in front of its test is from 2002 (0x5f there, 0x5b with * 2 at both places) and stands in the source now. Compiled for 2002, with names for the locals that give their places: one create_army behind the two branches for what is left of charmed_creatures; the branch of the diplomacy ends with charmed_creatures.clear(), so its creatures that found no place were lost there; no messages for the other player; the full army dialog made here; 12 bytes more in front of get_material_value, a copy of gain into diplomacy_value or another float: all calls at their distances. The order of the two experiences is the same in 2002; untried: which of the two copies of gain it was (both exact in the game)
- **ideas** `t_army::execute_script(t_army_scriptable_event, t_army *)`<br>army.cpp; 0x39e bytes, there 0x3b0; 43 calls; frame, signature; clue: param; unchanged in: -<br>tried 2026-12-25: the context as a local in three ways, a pointer to the script, no local for it, unused locals at three places, the new event through a counted pointer: 43 calls, +6 in front of the first stays (sub esp and lea edi beyond 0x80, this within: 36 bytes or more of temporaries below this, where the results of ?: lie, that no code uses); +12 is the virtual execute of 2002; untried: a function whose result of class type is not used
- **ideas** `t_army::trigger_event(t_army &)`<br>army.cpp; 0xf4 bytes, there 0xf7; 9 calls; constant; clue: local; unchanged in: 2.2<br>tried 2026-12-25: an unused local makes it 4 bytes shorter, int const k = 1 in front of the first test makes it equal: 2002 has a constant (or an int set to one) there; its name and value are not known, so it is left out; untried: a constant that the body could use
- **ideas** `t_army::init()`<br>army.cpp; 0x29c bytes, there 0x29e; 15 calls; ?; unchanged in: 2.2<br>tried 25 December by the search tool: m_scouting_range = 0 one line earlier, in front of m_in_owner_object_list: equal to 2002 in size and all 15 calls, but other code in Complete. So 2002 can have another order or another size of one member; which one, neither tells; untried: the order of Complete's own members beside that of the 1.0

## combat_ai

- **tried** `t_combat_ai::generate_ranged()`<br>combat_ai.cpp; 0xb0f bytes, there 0xab7; 126 calls; ?, frame; unchanged in: -<br>tried 2026-12-25: exact with both compilers; the parentheses of insertion and range_iter are a choice by RTM's cost, 2002 cannot tell. Compiled without the large area, with a set of points asked by its shape alone (is_hero_or_catapult() is Complete's) and with bool never_use = false, double weight = quiet_NaN() as two parameters more of the two ranged actions: equal but for 3 bytes of the frame; untried: none
- **ideas** `ai_check_retreat(t_battlefield &)`<br>combat_ai.cpp; 0x326 bytes, there 0x475; 43 calls, there 55; ?, registers, frame; clue: constant; unchanged in: offsets in 2.2<br>read 2026-12-25: 2002 sent the message to the network itself (6 calls more, 1.x of July 2002 too), Complete sends it through the window: the publisher rewrote that part; one call of 2002 at 0x16 behind the constructor of the window is not identified; untried: every form
- **ideas** `suggest_retreat(t_battlefield &, bool)`<br>combat_ai.cpp; 0x35f bytes, there 0x3cb; 42 calls; ?, frame, registers; clue: assertion, constant, param; unchanged in: no address<br>read 2026-12-25: 2002 knows neither t_combat_escape_data nor its functions: it kept the towns by pointer and asked each for its name (2 virtual calls), and the retreat over the network (4 calls) is the publisher's; of the bytes +60 not explained, around the choice of the text; untried: every form
- **ideas** `t_combat_ai::get_zoc_change_weight(int, const t_combat_creature &, bool, int)`<br>combat_ai.cpp; 0x20f bytes, there 0x21e; 25 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: ratio and value as doubles (`double value = (1.0 - ratio) * bonus; weight += value;`) under several names, each time all places equal but 3 bytes in front of would_interfere; untried: other names for total together with the two doubles, it has to lie beyond 0x80; the release has not been compiled with them

## combat_creature

- **tried** `t_combat_creature::get_melee_effect(const t_combat_creature &, int, t_effect_map &, const t_attack_angle &, const t_map_point_2d &) const`<br>combat_creature.cpp; 0x444 bytes, there 0x381; 42 calls, there 38; ?, signature, frame; unchanged in: -<br>tried 2026-12-25: the arc breath and its range are Complete's; 2002 asks only for the hydra strike and the three heads, calls get_multi_attack_targets with three arguments and has an iterator more behind the inner list that nothing uses; compiled so: all 38 calls, left 10 differences of 3, 6 and 12 bytes, places in a frame that passes 0x80; untried: none
- **tried** `t_combat_reader::t_combat_reader(t_battlefield &, std::streambuf &, unsigned short)`<br>combat_reader.h; 0x55 bytes, there 0x50; 2 calls; other parameters in 2002; ?; unchanged in: no address<br>tried 2026-12-25: the version of the saved combat is Complete's; compiled without it: both calls, left 1 byte, another register; untried: none
- **ideas** `t_combat_creature::get_ai_move_value(int) const`<br>combat_creature.cpp; 0x2a9 bytes, there 0x254; 14 calls, there 12; ?, frame; clue: param; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: the whole formula of 2002 has not been compiled, get_damage_increase_ai_value((low + high) * 0.5) * 0.5 is the first guess by the distances
- **ideas** `t_combat_creature::get_adjusted_number(int) const`<br>combat_creature.cpp; 0x1ad bytes, there 0x1a9; 5 calls; ?; unchanged in: 2.2<br>tried 25 December by the search tool: an int that nothing reads is equal to 2002 and exact in Complete. Fitted, so not put in; untried: one result variable with a single return

## simulated_combat

- **ideas** `t_simulated_combat::t_simulated_combat(t_creature_array &, t_player *, int, t_creature_array &, t_player *, int, t_adventure_map &, const t_adv_map_point &, t_town *, const t_combat_escape_data &)`<br>simulated_combat.cpp; 0x336 bytes, there 0x418; 24 calls, there 35; other parameters in 2002; ?, frame; unchanged in: 2.2<br>read 2026-12-25: 2002 has other arguments; read, nothing written out; untried: every form
- **ideas** `t_simulated_combat::t_simulated_combat(t_creature_array **, t_player **, t_town *, const t_adv_map_point &, bool, const t_abstract_grail_data_source &, int, const t_abstract_grail_data_source &, int, const t_combat_escape_data &)`<br>simulated_combat.cpp; 0x2d5 bytes, there 0x255; 17 calls, there 16; other parameters in 2002; frame, ?; clue: local; unchanged in: 2.2<br>read 2026-12-25: 2002 has other arguments; read, nothing written out; untried: every form
- **ideas** `t_simulated_combat::record_results(t_adventure_frame *)`<br>simulated_combat.cpp; 0x233 bytes, there 0x25a; 24 calls, there 26; ?, signature; unchanged in: 2.2<br>tried 2026-12-25: the parameters of post_process_combat_results as in 1.0, an array of two objects of 12 bytes and attacker_won(m_result) in a local: 25 of 26 places, 14 bytes too few in front of post_process_combat_results; untried: what fills the two objects, and which of the four questions about m_result it was; the release shows neither
- **ideas** `t_simulated_combat::choose_action(t_simulated_combat_creature &)`<br>simulated_combat.cpp; 0x32e bytes, there 0x332; 34 calls; frame, registers; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: can_shoot as an int

## town_window

- **ideas** `t_town_window::t_town_window(t_town *, t_army *, t_adventure_frame *)`<br>town_window.cpp; 0x1047 bytes, there 0xf74; 161 calls, there 153; ?, registers, frame; unchanged in: 2.2<br>tried 2026-12-25: compiled without Complete's bases (message processor, frame listener), chat window and close callback, with m_frame = frame behind m_army and one unused int more: equal. So 2002 has one local of 4 bytes more; its use and name are not known. untried: a local that keeps an answer without a call behind it
- **ideas** `t_town_window::build_all()`<br>town_window.cpp; 0x27e bytes, there 0x20c; 33 calls, there 27; ?; unchanged in: 2.2<br>tried 2026-12-25: Complete's own change with the loop of the branch of 2002: compiled without can_act(), with while (i &lt; count) { if (can_build(i)) create_building(i); i++ } and if (m_town_list != 0) in front of its update: all distances equal but two, -1 in front and +4 at the end. Read from the bytes: behind update_nobility_display() 2002 calls a virtual function of the window without arguments (0x14 with its check of the stack) and one more member function (0xe); January 2003 has neither. untried: on_close, update_size, on_materials_changed, on_towns_changed as the first, which would also explain the -1 and the 4 by the saved ESI
- **ideas** `t_town_window::creature_double_click(t_creature_array_window *, int)`<br>town_window.cpp; 0x12c bytes, there 0x17a; 10 calls, there 15; ?; unchanged in: 2.2<br>tried 2026-12-25: one block under m_army.get() != 0 \|\| is proven and in the source; the two updates that 2002 writes out are update_creature_windows() in Complete. Open: +4 between the constructor and run_modal, no call. tried 2025-12-25: dialog as t_window*, as a reference, declared outside, assigned in the call or in an if (0 or +6), run_modal of the new object itself (-6), its result kept (+0, 3 behind it), a bool local set to a constant (+4, but 3 more in the prologue), a bool local as the argument (+6 and 3). untried: run_modal of the new object itself with two bool locals, which has the length by count
- **ideas** `t_town_window::trigger_temporary_army_events()`<br>town_window.cpp; 0x15a bytes, there 0x164; 19 calls; ?; clue: param; unchanged in: 2.2<br>tried 2026-12-25: iterator behind the first if and a break for the end of the game are proven and in the source. Open: +10 between empty() and the last ->, no call and no further local (the prologue is ours); the four other programs have nothing there. tried 2025-12-25: continue for empty() in three forms (+5, a far jump), one more condition on a member (+12, on a counted pointer 25), the answer kept in a bool (+7 and 3 in the prologue), int = 0 (+7 and 3), ?: (+19 and 3). untried: a constant stored in a member or a global, which has the length (10), but no name; two far jumps (5 + 5)

## adventure_enemy_marker

- **ideas** `t_adventure_enemy_marker::mark_enemy(const t_army *, const t_adventure_path_finder_enemy_data_view &, t_skill_mastery)`<br>adventure_enemy_marker.cpp; 0xb32 bytes, there 0xac8; 45 calls, there 46; frame, ?, registers; unchanged in: -<br>not looked at again 2026-12-25; untried: the calls of 2002 beside ours place by place, to find the one call more
- **ideas** `t_adventure_enemy_marker::find_blocked_directions(const t_adventure_path_point &, const t_creature_array &, bool, t_adv_map_point *, bool *, bool *)`<br>adventure_enemy_marker.cpp; 0x216 bytes, there 0x212; 11 calls; ?; unchanged in: -<br>tried 2026-12-25: the unread test of the ramp without its answer and the search tool's changes of one statement: nothing exact nearer than an unread point. untried: a table that is no function's (the byte left over is a register)
- **ideas** `t_adventure_enemy_marker::mark_enemies(const t_adv_map_point &, int, int)`<br>adventure_enemy_marker.cpp; 0x4be bytes, there 0x4d7; 36 calls; ?, frame; unchanged in: -<br>tried 2026-12-25: about 100 forms with up to three changes: a copy of row_count, if (owner == 0) return; behind the locals and one unread local together have the length of 2002, but Complete and 1.0 have no such test, so the 22 bytes are something that release drops. untried: values worked with and not used in place of the test (it is 8 of the 22 bytes)

## ai_combat_data_cache

- **tried** `mark_multi_headed_attacks(t_battlefield &, t_isometric_map<double> &, const t_combat_creature &, const t_combat_creature &, double, t_ai_combat_data_cache &)`<br>ai_combat_data_cache.cpp; 0x32d bytes, there 0x2fd; 33 calls, there 32; ?; unchanged in: -<br>tried 2026-12-25: Retail bug, natural: get_attack_range() + has_ability(arc breath) ? k_breath_range : 2, parentheses forgotten; the form with has_ability first and != 0 is exact too, but nobody would write it. The range is get_attack_range() + 2 in 2002 and in US 2.2, the arc breath in it is Complete's; compiled so: all 32 calls, left +3 and -3, the places of arc and range in the frame; untried: none
- **tried** `t_ai_combat_data_cache::generate_attack_angles(const t_combat_creature &, const t_attackable_object &, t_combat_path_finder &, t_attack_angle_list &)`<br>ai_combat_data_cache.cpp; 0x6e4 bytes, there 0x6e7; 66 calls; frame; unchanged in: -<br>tried 2026-12-25: natural and inferred; start.row and start.column in place of the two ints beside the unused point: 98.42. equal to 2002 but 3 bytes, the place of one local; compiled: the 66 calls agree, left one difference of 3 bytes, a place in the frame; untried: none
- **ideas** `t_ai_combat_data_cache::generate_base_area_effect_point_set(t_area_effect_shape, bool, t_area_effect_point_set &)`<br>ai_combat_data_cache.cpp; 0xaac bytes, there 0xaaf; 111 calls, there 112; other parameters in 2002; ?, signature; unchanged in: -<br>tried 2026-12-25: natural and proven. is_inside is an int: 0x44 bytes from the last footprint to operator new as in 2002, with a bool 0x4b, though Complete is exact with both. 2002 has no is_fire, and where Complete asks whether the list of the point is empty it asserts it: !empty() in the first loop, size() in the second. Tried so: all 112 calls, left the places in the frame (3 each) and 7 bytes at the switch, where three shapes and one number more fit. untried: the order of the cases, a default that sets the number once more

## blacksmith_window

- **ideas** `t_blacksmith_window::create_item_display(t_artifact_type, t_window *, t_blacksmith_item_struct *)`<br>blacksmith_window.cpp; 0xfa6 bytes, there 0xf50; 130 calls, there 127; class, ?; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of all locals at once from the form of the note below (15 bytes in seven places)
- **ideas** `t_blacksmith_window::subtract_from_total_cost(int)`<br>blacksmith_window.cpp; 0xbb bytes, there 0x107; 5 calls, there 7; ?; unchanged in: no address<br>read 2026-12-25: 2002 has two calls more in front of check_buy_button_disable(), 76 bytes, not known: by the length it asks for the gold and enables the button, which Complete does in check_buy_button_disable; untried: every form
- **ideas** `t_blacksmith_window::t_blacksmith_window(const t_town *, const t_army *, t_adventure_frame *, t_window *)`<br>blacksmith_window.cpp; 0x1590 bytes, there 0x1562; 176 calls, there 175; ?, registers, frame, class; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: one variable more that is only declared (names.py tells which sizes give the 3 bytes in front of m_bitmaps)

## combat_obstacle_placer

- **ideas** `t_combat_obstacle_placer::examine(const t_map_point_2d &)`<br>combat_obstacle_placer.cpp; 0x369 bytes, there 0x2f7; 29 calls, there 27; ?, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: all changes of one statement, up to three at once: nothing exact nearer. untried: the names of weights, maximum and weight by their places in the frame, all three at once
- **ideas** `t_combat_obstacle_placer::place_obstacle(const std::string &, const t_map_point_2d &)`<br>combat_obstacle_placer.cpp; 0x44f bytes, there 0x452; 29 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: all changes of one statement: nothing nearer. untried: one i for the three loops together with another form of get_weight, which falls with it
- **ideas** `t_combat_obstacle_placer::execute()`<br>combat_obstacle_placer.cpp; 0x545 bytes, there 0x542; 51 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: all changes of one statement: nothing nearer. untried: another name for the unused point

## recruit_dialog

- **ideas** `t_recruit_dialog::add_cost_icons(const std::string &, t_window_list &, std::vector<t_text_window *> &, const std::string &)`<br>recruit_dialog.cpp; 0x90c bytes, there 0x8f2; 84 calls; frame, registers, ?; unchanged in: 2.2<br>tried 2026-12-25: with rect.left and rect.top: a search over names, sizes and variables used twice, ten rounds: with help, rect and material_rect in other places of the frame the size is that of 2002 (0x8f2), left +6 in front of width() and of height() of icon_rects[place], -6, -3 and -3 at window; untried: place and icon_rects beyond 0x80 (that is just 6) with text_rects nearer, and window declared in front of the loop
- **ideas** `t_recruit_dialog::t_recruit_dialog(t_window *, t_adventure_frame *, t_creature_type, int, const t_material_array &, int)`<br>recruit_dialog.cpp; 0x1e8 bytes, there 0x1c3; 19 calls, there 18; other parameters in 2002; ?, registers; clue: listener; unchanged in: 2.2<br>read 2026-12-25: Complete's own two forms, both call initialize; untried: every form
- **ideas** `t_recruit_dialog::t_recruit_dialog(t_window *, t_adventure_frame *, t_creature_type, int, const t_material_array &, t_cached_ptr<t_bitmap_group>, int)`<br>recruit_dialog.cpp; 0x1f0 bytes, there 0x1cb; 20 calls, there 19; other parameters in 2002; ?, registers; clue: listener; unchanged in: 2.2<br>read 2026-12-25: Complete's own two forms, both call initialize; untried: every form

## saved_combat

- **tried** `t_saved_combat::launch(t_adventure_map *, t_adventure_frame *)`<br>saved_combat.cpp; 0xa1b bytes, there 0x231; 111 calls, there 37; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-25: compiled without Complete's part (the local and remote sides, the listener, the timer, the holder): 32 of 37 calls equal; left: the five behind set_in_combat(false) at the end, f f 10 b 15, a virtual function of m_context last; untried: none
- **tried** `t_saved_combat::read(std::streambuf &, t_adventure_map *)`<br>saved_combat.cpp; 0x463 bytes, there 0x280; 51 calls, there 25; ?, frame; unchanged in: -<br>tried 2026-12-25: compiled without Complete's local context, versions 1 and 2, the coliseum, the second and third argument of the readers: all 25 calls equal; left: 13 bytes in the switch over the kinds, which 2002 has fewer of; untried: none
- **ideas** `t_combat_context_adv_object::write(std::streambuf &) const`<br>saved_combat.cpp; 0x109 bytes, there 0x15a; 10 calls, there 12; frame, ?; unchanged in: 2.2<br>read 2026-12-25: named id as in 2002; left: 75 bytes behind the first write_adventure_global_id, m_army-> (11) and a virtual function of it (3a, b more than get_adventure_object, so with an argument or a far slot) whose result goes into a local, and 6 bytes of frame for it; which function is not known, Complete has none; untried: every form

## simple_dialog

- **ideas** `yes_no_dialog(const std::string &, t_screen_point, bool)`<br>simple_dialog.cpp; 0x26 bytes, there 0x13b; 2 calls, there 17; other parameters in 2002; ?; unchanged in: 2.2<br>read 2026-12-25: only in Complete, no helper fits; untried: every form
- **ideas** `ok_dialog(const std::string &, t_screen_point, const std::string &, bool)`<br>simple_dialog.cpp; 0x15f bytes, there 0x130; 21 calls, there 17; other parameters in 2002; ?; unchanged in: 2.2<br>read 2026-12-25: only in Complete, no helper fits; untried: every form
- **ideas** `ok_dialog(const std::string &, bool, const std::string &, bool)`<br>simple_dialog.cpp; 0xb9 bytes, there 0xb5; 6 calls; other parameters in 2002; signature; unchanged in: 2.2<br>read 2026-12-25: only in Complete, no helper fits; untried: every form

## sound

- **ideas** `-::t_sound_player::update()`<br>sound.cpp; 0x29c bytes, there 0x1c0; 19 calls, there 14; frame, ?; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: compiled without the switch over the two halves and without the question whether the sound still plays, with an unsigned long local set to 0 and one call through a pointer in front of m_sync_list.on_idle(): 14 calls as in 2002, but 7 bytes less in front of SetVolume and 3 more behind it. 1.1 of July 2002 has the function too, there SetVolume is followed by the sync list at once, without a switch, a call or a member that is set. So the call of 2002 came after July, and Complete has something else in its place: it is no part of our text; untried: 7 bytes are also a member of one byte set to a constant, and 0x25 bytes with a call fit GetStatus(&status) with 6 bytes more
- **ideas** `-::t_sound_player::create_buffer()`<br>sound.cpp; 0x1fb bytes, there 0x205; 21 calls, there 22; ?; unchanged in: 2.2<br>tried 2026-12-25: compiled without m_state and with create_events(m_buffer_size) behind the assert: 21 of 22 distances equal; left are 5 bytes between get_bits_per_sample and the call of create_buffer (92 for 97). About 110 forms: other orders of the factors -10 to +18; a local for the block, the bytes of a sample, the flags or the position -6 to +16. Those with 97 (int bytes = bits / 8, then channels * bytes, with the position before the average; or bits >> 3 with a local for the flags or the position) are not exact in Complete with either compiler. 1.1 of July 2002 has the statements in our order; untried: a member that is set to a constant there (7 bytes) with two bytes less elsewhere, and the flags put together with \|= in steps
- **ideas** `t_direct_sound_object::create_buffer(WAVEFORMATEX *, int, int)`<br>sound.cpp; 0xa7 bytes, there 0xa8; 4 calls; ?; unchanged in: no address<br>tried 2026-12-25: one byte more behind the assertion, between memset and the check of CreateSoundBuffer; tried 25 December: nothing compiled, read only: every load and store there has the same length in any register, so it is not the order of the four members; untried: another way to give dwSize or the third argument 0

## adv_altar

- **tried** `t_adv_altar::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>adv_altar.cpp; 0x68a bytes, there 0x678; 73 calls; ?, signature; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: nothing beyond the note
- **ideas** `t_adv_altar::select_skill_for_computer(t_army &)`<br>adv_altar.cpp; 0x2ab bytes, there 0x2d5; 21 calls, there 22; signature, ?; unchanged in: 2.2<br>tried 2026-12-25: `else assert(false);` behind the block of best_hero gives the call of 2002 and its 28 bytes; then 7 bytes are left in front of destroy(), as long as an int set to a constant. The 1.0, the 1.1 and the 1.x of January 2003 have no trace of either; untried: a loop or a second assert behind it, a message to the developers; compiled before: learn_skill and update_class have a bool more in 2002; behind update_class it has one call more that Complete and the Mac do not have, not known which (28 bytes to the check of its stack, 30 on to that of destroy()); compiled so: every other distance equal

## adv_blacksmith

- **tried** `t_adv_blacksmith::create_items_list()`<br>adv_blacksmith.cpp; 0x51d bytes, there 0x44a; 52 calls, there 43; other parameters in 2002; frame, ?, registers; unchanged in: 2.2<br>tried 2026-12-25: compiled with arrays of t_artifact_type for the three arrays of artifacts and with one class: 40 of 43 distances equal. Left: 36 bytes and one call between the test at the start and get_allowed_artifacts (38, 20, 25 there; 29, 18 here), not known; Complete has nothing there; untried: none
- **tried** `t_adv_blacksmith::t_adv_blacksmith(const std::string &)`<br>adv_blacksmith.cpp; 0x133 bytes, there 0x1ac; 4 calls, there 8; frame, ?; clue: param; unchanged in: offsets in 1.1 and 2.2<br>tried 2026-12-25: compiled as one class with its base, the arrays holding types: the four constructors are equal. Left: the vector tables are 6 and 4 bytes longer, for functions that only Complete has or had not yet, and three calls of 33 bytes each fill the three arrays, which Complete does not, since a t_artifact has a constructor; untried: none

## adventure_spell

- **tried** `-::t_mire_targeter::is_targetable(const t_army &) const`<br>adventure_spell.cpp; 0x21a bytes, there 0x217; 16 calls; ?; unchanged in: 2.2<br>read 2026-12-25: equal to 2002 but for the order of the two at the creatures: the function has one block for the armies of other teams, with the range as an int constant in it (7 bytes; its name and the 15 in it are inferred). The debug branch asks for the bonus of the dampener first, by a plain function of the map info; the game and July 2002 fetch the creatures first; untried: none
- **ideas** `t_adventure_frame::cast_town_gate(t_creature_array &, int, const t_spellbook_window_data &, t_town *)`<br>adventure_spell.cpp; 0x473 bytes, there 0x3ea; 56 calls, there 48; ?, frame; unchanged in: -<br>tried 2026-12-25: army[caster] given to pay_cost directly, no set_owner and no update_state (both are of Complete): 48 calls each. Left: 3 bytes more in front of teleport. It is not the place of point beyond 0x80, because its uses at find_nearest_town agree. untried: a second name for the army or for the point between the test and teleport

## ai_value

- **tried** `t_artifact_value_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect &)`<br>ai_value.cpp; 0x3dc bytes, there 0x406; 40 calls, there 41; ?, registers; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: exact in Complete; 99.99 against the Chinese edition (87.48 before), left there: the destructor call at +0x3f5 leads to ~set and with us to ~_Tree. 1.0 and 1.1 have the code of Complete: const sets, iterators without a value in the declaration; the debug build has another version of the function. As it was before (sets not const, iterators with their value) compiled without Complete's silence in the last case (2002 has one more local set to a constant beside best, and behind the loop adds hero->ai_value() times one factor to m_value): equal; whether the factor is a constant, or best times that local, the bytes do not tell; July 2002 has the present form; untried: none
- **ideas** `ai_value_of_magic_skill_increase(t_town_type, const t_hero *, t_skill, const t_creature_array *)`<br>ai_value.cpp; 0x1b2 bytes, there 0x1d2; 17 calls, there 18; ?; clue: assertion; unchanged in: 2.2<br>tried 2026-12-26: a statement in front of additional_bonus: float x = ai_value_of_spell(hero, k_generic_spells[alignment], army, false) 4 bytes too many, ai_get_spell_damage(k_generic_spells[alignment], hero) 2 too few, both else equal, so its arguments have 17 bytes and its answer is kept as a float; ai_value_of_generic_damage_spell_amount brings a conversion that 2002 lacks; assert(hero != 0) does not fit. untried: a function (spell, hero, small constant); the game does not have the call

## artifact_properties

- **tried** `get_potion_effect(t_artifact_type)`<br>artifact_properties.cpp; 0x22c bytes, there 0x240; 3 calls; ?; unchanged in: 2.2<br>tried 25 December by the search tool: 23 bytes more in 2002; two changes together fill them and are exact in Complete: the test of s_effects_ready in a bool that is compared with true, or the number of the potions in an int first and the result in a local. None is proven, so none is put in; one potion more in the table (+20) fits, too
- **ideas** `get_icon(t_artifact_type)`<br>artifact_properties.cpp; 0x33a bytes, there 0x340; 34 calls; signature; clue: param; unchanged in: 2.2<br>tried 2026-12-25: 34 calls agree, 6 bytes too few in the loop between is_cut and get_properties; a bool local or a copy of the type gives the 6 but turns the registers behind it by one (last distance +1), so it is code that uses no register: `cmp [type], number` with a jump, or a store of 16 bits; untried: a second condition of the loop, an assertion that is compiled out to a comparison

## attack

- **tried** `t_attack::resolve()`<br>attack.cpp; 0x1195 bytes, there 0x1069; 159 calls, there 139; ?, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: -20 calls and 261 bytes are Complete's five rolls with the ids of both creatures, the other 39 are 13 locals that lie nearer to EBP for want of the ids (3 bytes each); compiled: the 139 calls agree, left 3 differences, all multiples of 3, places in the frame; untried: none
- **tried** `t_attack::check_random_curse()`<br>attack.cpp; 0x2c1 bytes, there 0x29e; 27 calls, there 23; ?; unchanged in: offsets in 2.2<br>tried 2026-12-25: the random number with the ids of both creatures is Complete's; compiled with random(count): all 23 calls, left +6, -3 and -3, places in the frame; untried: none

## basic_dialog

- **ideas** `t_basic_dialog::add_display_window(t_window *, const std::string &)`<br>basic_dialog.cpp; 0x1c6 bytes, there 0x1e7; 20 calls, there 21; ?; unchanged in: 2.2<br>tried 2026-12-25: read only, nothing new compiled: the 160 stands in 1.0, 1.1, 1.x and Complete, so the 26 bytes of 2002 are a value that the release does not use; untried: std::min(160, length * 8 + 40) and the order of its two locals (as an if it is one byte off)
- **ideas** `t_basic_dialog::set_text(const std::string &, t_justification)`<br>basic_dialog.cpp; 0x298 bytes, there 0x2a3; 34 calls, there 35; ?; unchanged in: 2.2<br>tried 2026-12-25: read only; untried: get_width() or is_visible() as a statement of its own in front of max_width (8 bytes, the release drops an inline without effect)

## buy_building_window

- **tried** `t_buy_building_window::t_buy_building_window(t_town *, t_window *, t_adventure_frame *)`<br>buy_building_window.cpp; 0x784 bytes, there 0x75e; 72 calls, there 71; other parameters in 2002; ?, frame; clue: listener; unchanged in: -<br>tried 2026-12-25: compiled without the listener and its parameter, which are Complete's: all calls equal, one local lies elsewhere; untried: none
- **ideas** `t_buy_building_window::create_buttons(t_window *)`<br>buy_building_window.cpp; 0x1131 bytes, there 0x10e9; 130 calls; frame; clue: param; unchanged in: -<br>tried 2026-12-25: names.py from our text: buttons, image and position in other places of the frame: size as in 2002 (0x10e9), left five places of 3 bytes (+3 at a get_rect, -3 behind the second bar, -6 at get_width, +3 twice at the unary minus); untried: the same without the bar of k_state_not_owner and all names at once

## castle_window

- **ideas** `t_castle_window::create_creature_window(t_screen_rect &, t_creature_type, t_town_building, int, int)`<br>castle_window.cpp; 0x284f bytes, there 0x2a09; 329 calls, there 348; other parameters in 2002; ?, frame, registers, class, signature; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of the locals from the version of the note below
- **ideas** `t_castle_window::t_castle_window(t_town *, t_town_window *, int)`<br>castle_window.cpp; 0x15dd bytes, there 0x15b2; 191 calls, there 188; ?, frame, signature; clue: constant; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: what the int that is set to 0 in front of get_map() was for

## chain_lightning

- **ideas** `-::t_chain_bolt::get_next_target()`<br>chain_lightning.cpp; 0x31b bytes, there 0x304; 45 calls, there 42; ?; unchanged in: offsets in 2.2<br>tried 2026-12-25: all changes of one statement: nothing nearer. untried: the roll put into a number first, with an iterator of its own in front, compiled without Complete's four calls for the ids
- **ideas** `t_chain_lightning::cast_on(t_counted_ptr<t_combat_creature>, t_counted_ptr<t_combat_creature>, int, bool)`<br>chain_lightning.cpp; 0x2b8 bytes, there 0x2bb; 30 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: all changes of one statement: nothing nearer. untried: the names of the locals by their places in the frame

## combat_ai_melee_action

- **ideas** `t_combat_ai_melee_action::perform_action()`<br>combat_ai_melee_action.cpp; 0x3bf bytes, there 0x3d8; 38 calls, there 40; ?; unchanged in: offsets in 2.2<br>not looked at 2026-12-25; untried: names for the kept result of can_see_cell
- **ideas** `get_alternate_move_time(const t_combat_creature &, const t_map_point_2d &, t_counted_ptr<t_abstract_combat_object> &, t_map_point_2d &)`<br>combat_ai_melee_action.cpp; 0x3e4 bytes, there 0x40e; 34 calls, there 35; ?, registers, frame; clue: param; unchanged in: -<br>not looked at 2026-12-25; untried: the size of the path in a local in front of the comparison

## combat_spell_single_target

- **tried** `-::t_town_gate::begin_casting()`<br>combat_spell_single_target.cpp; 0x424 bytes, there 0x3fc; 43 calls, there 45; signature, ?, registers, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: not compiled in 2002's form; left: behind the end of the first test 2002 has other calls (1c f 21 f 8 11, then begin_spell at 25) where Complete reads t_combat_escape_data; f and 21 fit a pointer that is tested for 0 and a virtual function of it; the four texts stand behind three tests (25 9, 1e 9, 19 9, c 9) and not in a switch, and ok_dialog has one argument less (-2 twice); its battlefield has find_nearest_town(bool, bool &, bool &) const, which Complete has not and which may be one of the calls, not proven; untried: none
- **ideas** `-::t_spell_berserk::get_weight(const t_combat_creature &, bool) const`<br>combat_spell_single_target.cpp; 0x36f bytes, there 0x366; 32 calls; class, frame; clue: local; unchanged in: offsets in 2.2<br>not looked at 2026-12-25; untried: names for its locals, `this` has to lie nearer

## dialog_caravan_creation

- **ideas** `t_dialog_caravan_creation::init_dialog()`<br>dialog_caravan_creation.cpp; 0x4d31 bytes, there 0x4c3f; 754 calls, there 739; signature, frame, ?, class; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of all locals at once from the form of the note below (only places of 3 bytes are left)
- **ideas** `t_dialog_caravan_creation::buy_clicked(t_button *)`<br>dialog_caravan_creation.cpp; 0x602 bytes, there 0x534; 52 calls, there 45; ?, signature, frame; unchanged in: 2.2<br>tried 2026-12-25: not looked at in this round; untried: ok_dialog without its last argument in both places (2 bytes each), which other units have as Complete's own

## dialog_caravan_view

- **tried** `t_dialog_caravan_view::t_dialog_caravan_view(t_window *, t_adventure_frame *, t_adventure_map &)`<br>dialog_caravan_view.cpp; 0x106 bytes, there 0xd1; 8 calls, there 6; other parameters in 2002; ?; clue: listener; unchanged in: 2.2<br>tried 2026-12-25: the listener and m_town are Complete's (2 calls); the map is a reference as in 2002; compiled without the two: the destructor is equal; untried: none
- **tried** `t_dialog_caravan_view::update_visible(int)`<br>dialog_caravan_view.cpp; 0x85b bytes, there 0x850; 96 calls; frame, ?, registers; unchanged in: 2.2<br>tried 2026-12-25: 2002 takes get_arrival_day() - get_displayed_day() in one expression (-2 bytes), tried: Complete asks for today first; untried: none

## fireball

- **tried** `-::t_cloud_of_confusion::ai_weight(const t_combat_creature &) const`<br>fireball.cpp; 0x17c bytes, there 0x182; 14 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: compiled with a second constant to multiply the result with (* 0.01 * 0.5): equal; Complete has only the one, and the value of the other is not known; untried: none
- **ideas** `-::t_fireball_releaser::compute_origin(const t_map_point_3d &, const t_map_point_3d &) const`<br>fireball.cpp; 0x155 bytes, there 0x15c; 12 calls; ?, frame; unchanged in: 2.2<br>read 2026-12-25: t_map_point_3d sum(0, 0, 0) put in; open are the 3 bytes in front of `cell >> 4`; the 4 in front of `sum += step` follow from them, they make the jump over the loop a long one. Other names for cell and point, or one local more, do not bring them; untried: every form

## kingdom_overview_window

- **ideas** `t_kingdom_overview_window::hero_portrait_clicked(t_button *, int)`<br>kingdom_overview_window.cpp; 0x19b bytes, there 0x1bf; 18 calls, there 20; ?, registers; unchanged in: 2.2<br>tried 2026-12-25: read with 1.1, which has m_hero_armies[index] and m_heroes[index] and no trace of the other calls: the bytes between the calls are 25, 14 and 18, and 18 is a value taken from an operator[] before the next one; untried: m_armies[index] and then a comparison of index with size() of a list (5 + 13 bytes)
- **ideas** `t_kingdom_overview_window::hero_spellbook_clicked(t_button *)`<br>kingdom_overview_window.cpp; 0x197 bytes, there 0x190; 16 calls; signature; unchanged in: 2.2<br>tried 2026-12-25: not looked at again; 3 bytes left are a place in the frame; untried: names.py from the form of the note below

## mage_guild_window

- **tried** `t_mage_guild_window::t_mage_guild_window(const t_town *, const t_army *, t_window *, t_adventure_frame *)`<br>mage_guild_window.cpp; 0xacb bytes, there 0xaa8; 102 calls, there 101; other parameters in 2002; ?, frame; unchanged in: 2.2<br>tried 2026-12-25: compiled without the listener and its parameter, which are Complete's: all calls and sizes equal, one local lies elsewhere. The assert of the index in front of the background is in the debug build; its condition is a guess; untried: none
- **ideas** `t_mage_guild_window::create_spell_icons()`<br>mage_guild_window.cpp; 0x1094 bytes, there 0x109a; 151 calls; frame, class, ?; unchanged in: -<br>tried 2026-12-25: names.py: each local in each of the 16 places, one local more, one variable used twice: only 3 bytes nearer; untried: the message with the words in another order (one call stands earlier in 2002)

## map_renderer

- **tried** `t_map_renderer::subtile_hit_test(const t_screen_point &, t_map_point_2d &) const`<br>map_renderer.cpp; 0x260 bytes, there 0x293; 18 calls, there 19; ?; unchanged in: no address<br>tried 2026-12-25: open, only the editor calls it: 2002 has one assertion more, behind y. Compiled with assert(y >= 0 && y &lt; k_adventure_tile_height - level_top_y * 2): all 19 calls, the one distance in front of the assertion 5 bytes short, so its condition is another one (28 bytes, three comparisons or a longer one); within the bounds tile_top_y and tile_bottom_y it is 11 or 12 short; untried: none
- **ideas** `t_map_renderer::t_impl::on_terrain_changed_helper(const t_vector_set<t_map_point_2d> &, const std::map<int, int> &, const std::map<int, int> &, t_clip_list &)`<br>map_renderer.cpp; 0x260 bytes, there 0x2ea; 24 calls, there 30; ?; unchanged in: no address<br>read 2026-12-25: open, only the editor calls it: up to the test of the iterator equal in both loops, and equal from the += of the clip list on. Between them 2002 has five calls (19 b 20 48 3f, in the second loop 19 b 20 48 42), where ours, which agrees with the editor of Complete, has the height of the column and intersection; not known; untried: every form

## player

- **ideas** `t_player::write(std::streambuf &) const`<br>player.cpp; 0x2ca bytes, there 0x1ee; 23 calls, there 17; ?, class, registers; unchanged in: 2.2<br>tried 2026-12-25: without what follows m_seen_town_boosters, 160 forms of one or two changes: 4 distances of 1 byte stay, from the place behind the two loops on the register for a member's address is one step further; the places of m_color, m_is_computer, m_funds and m_team lie within 0x80 in 2002; untried: a statement of the same length with one register fewer between m_name and m_has_max_level
- **ideas** `t_player::ai_calculate_resource_demand(int)`<br>player.cpp; 0x5ea bytes, there 0x5ed; 54 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: all 54 calls; tried 2026-12-25: nothing new; +3: new_option lies 4 bytes further down in the frame of 2002; untried: other names for the locals that share its place in the table of names (docs/matching/README.md), or one local more in front of it

## quest_site

- **ideas** `t_quest_origin_site::write_impl(std::streambuf &) const`<br>quest_site.cpp; 0x214 bytes, there 0x1bb; 16 calls, there 14; frame, ?, registers; unchanged in: offsets in 2.2<br>tried 2026-12-25: counted, not compiled: the 14 bytes in front of the first put are two locals set to constants (7 each; the frame is already filled by rep stosd there). untried: int const version and a second one in front of the put, in the copy without m_completed
- **ideas** `t_quest_origin_site::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>quest_site.cpp; 0x489 bytes, there 0x4e3; 35 calls, there 37; ?, signature, registers, frame; unchanged in: -<br>tried 2026-12-25: nothing new. untried: the virtual functions of 2002 that the site has and Complete lacks, by the names in the debug map

## report_combat_results

- **tried** `post_process_combat_results(t_creature_array **, t_player **, t_creature_array *, t_combat_result, t_window *, const t_town *, const t_combat_escape_data &)`<br>report_combat_results.cpp; 0x57c bytes, there 0x4ff; 60 calls, there 41; other parameters in 2002; ?, frame, registers; unchanged in: 2.2<br>tried 2026-12-25: compiled with the parameters of 2002, the map from the armies or the town, and find_nearest_town and get_name for the names of Complete: all calls equal but one that has 18 bytes and builds an array of 2 without a destructor, behind texts; with it 11 bytes and the places of two locals are left, not known; if (resurrects[side]) is from it; untried: none
- **tried** `check_for_prisoners(t_creature_array &, t_player *, t_creature_array &, t_player *, const t_adv_map_point &, t_town *, t_artifact_list &, bool)`<br>report_combat_results.cpp; 0x692 bytes, there 0x719; 59 calls, there 73; other parameters in 2002; ?, registers, frame; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: compiled without keeps_artifacts, with new t_town_prisoner and the dialog of show_prisoner_message in it: all calls equal; left are 5 bytes less in front of the loop over the towns, not known, and 3 for the place of one temporary; town = 0 with a second test and the color in a local are from it; untried: none

## script_increase_experience

- **ideas** `t_script_increase_experience::execute(const t_script_context_army &, t_counted_ptr<t_script_action_execution_context> &) const`<br>script_increase_experience.cpp; 0x139 bytes, there 0x3c; 13 calls, there 4; other parameters in 2002; ?; unchanged in: -<br>read 2026-12-25: Complete's own, read: no helper is written out; untried: every form
- **ideas** `t_script_increase_experience_level::execute(const t_script_context_army &, t_counted_ptr<t_script_action_execution_context> &) const`<br>script_increase_experience.cpp; 0x139 bytes, there 0x3c; 13 calls, there 4; other parameters in 2002; ?; unchanged in: -<br>read 2026-12-25: Complete's own, read: no helper is written out; untried: every form

## summoning_spell

- **tried** `t_summoning_spell::begin_casting()`<br>summoning_spell.cpp; 0x4ad bytes, there 0x2ef; 50 calls, there 30; frame, class, ?; unchanged in: -<br>tried 2026-12-25: 2002 asks for the player and gives it to the creature, as in cast_and_mirror (compiled in, the call agrees), and has no message when there is no room; the rest of the difference is Complete's own code; untried: none
- **ideas** `get_summoning_value(const t_combat_creature &, const t_combat_creature &, t_creature_type, int)`<br>summoning_spell.cpp; 0x3d7 bytes, there 0x3ff; 36 calls, there 37; ?, signature, frame; unchanged in: -<br>tried 2026-12-25: with get_player(defender) and the constructor of 2002 (Complete dropped both) the calls agree. ranged_value is one expression with the division (put in, exact, the distance in front of get_range_effect is equal now). 12 bytes are left behind the comparison, the length of one copy of a double: `if (value > ranged_value) ranged_value = value; value = ranged_value;` is EQUAL there but gives 99.18 in Complete; `damage = ranged_value;` in front, or a second assignment inside or behind the if, is EQUAL and exact, but nothing says which double was copied. No result: names of the locals (ten), one or two locals more (the temporaries move, +9), a reference, a ternary (+32), an array; untried: `if (value > x) x = value;` with a macro of 2002, or the form of the 1.0 program (0.886 alike), whose machine code would show whether Complete changed the comparison

## town_prison_window

- **ideas** `t_town_prison_window::create_frames(const t_screen_point &, int, t_window *)`<br>town_prison_window.cpp; 0x837 bytes, there 0x82a; 73 calls; frame, ?; clue: param; unchanged in: -<br>tried 2026-12-25: names.py from our text: name, button and position in other places of the frame: of 0x837 for 0x82a left 0x83d with places of 3 and one of 4 bytes; untried: the same from the form of the note below (with the point and the flag), all names at once
- **ideas** `t_town_prison_window::t_town_prison_window(t_town *, t_adventure_frame *, t_window *)`<br>town_prison_window.cpp; 0x1460 bytes, there 0x141c; 181 calls, there 179; ?, signature; clue: listener; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: continue or return in place of a nested block (that is one byte, as in t_dialog_school_of_magic::choose_skill)

## abstract_combat_object

- **tried** `t_abstract_combat_object::t_abstract_combat_object(t_battlefield *)`<br>abstract_combat_object.cpp; 0xfe bytes, there 0x127; 10 calls, there 11; ?; clue: assertion; unchanged in: 2.2<br>tried 2026-12-25: compiled with m_view_rect(0, 0, 0, 0): its 8 bytes equal; left: 33 bytes at the end, one call at 1e and 30 behind it; t_screen_point(0, 0) assigned to a member gives 1b or 14 and 3 bytes of frame that 2002 has not, so it is a call on a member itself, not known; Complete has neither; untried: none

## adv_abandoned_mine

- **ideas** `t_adv_abandoned_mine::visit(t_army *, t_adventure_frame *, t_creature_array &)`<br>adv_abandoned_mine.cpp; 0x980 bytes, there 0x985; 114 calls; signature, ?; clue: constant; unchanged in: 2.2<br>read 2026-12-25: the 7 bytes are `int const k = N;` (or an int set once) behind is_computer(), as in t_army::trigger_event; untried: one constant that both could have meant (days, a count of creatures)

## adv_dwelling

- **tried** `-::create_model_name(t_creature_type)`<br>adv_dwelling.cpp; 0xf5 bytes, there 0xf3; 6 calls; ?, registers; unchanged in: 2.2<br>tried 2026-12-25: the 3 bytes at the assert of the type are very likely its line: below 128 in 2002, 141 here (push of one byte or of four); not compiled with #line; untried: none

## adv_mages_chest

- **ideas** `t_adv_mages_chest::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>adv_mages_chest.cpp; 0x576 bytes, there 0x55e; 58 calls; frame; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: only places of locals in the frame differ: compute which locals lie near and far in 2002, then try their names and scopes

## adv_object_model

- **ideas** `t_adv_object_model_base_base::write_footprint(std::streambuf &) const`<br>adv_object_model.cpp; 0x1b9 bytes, there 0x1c0; 12 calls; ?; clue: constant; unchanged in: no address<br>read 2026-12-25: +7 behind the third put is an int set to a constant and not read; its name and value are not known, so it is left out; every other distance is equal; untried: every form

## adv_prison

- **ideas** `t_adv_prison::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>adv_prison.cpp; 0x442 bytes, there 0x448; 58 calls; frame; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: a local without a value, or other names, so that the temporary sound passes 0x80; it changes nothing in the game; compiled before: +6 is only the place of the temporary sound beyond ebp-0x80: 2002 had one local of 4 bytes more, which nothing reads; compiled: the 58 calls agree, left 2 differences, all multiples of 3, places in the frame

## adv_sea_chest

- **ideas** `t_adv_sea_chest::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>adv_sea_chest.cpp; 0x8b6 bytes, there 0x8c8; 97 calls; frame; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: only places of locals in the frame differ: compute which locals lie near and far in 2002, then try their names and scopes

## adv_tavern

- **tried** `t_adv_tavern::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>adv_tavern.cpp; 0x6af bytes, there 0x686; 78 calls; frame, signature, ?; clue: local; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: nothing beyond the note

## adv_treasure_chest

- **ideas** `t_adv_treasure_chest::give_artifact(t_army *, t_level_map_point_2d, t_direction, t_adventure_frame *)`<br>adv_treasure_chest.cpp; 0x458 bytes, there 0x443; 48 calls; frame; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: only places of locals in the frame differ: compute which locals lie near and far in 2002, then try their names and scopes

## adventure_events_mover

- **ideas** `t_adventure_event_mover::preprocess_path(const t_adventure_path &, t_level_map_point_2d)`<br>adventure_events_mover.cpp; 0xec bytes, there 0xf7; 6 calls; frame, ?; clue: local; unchanged in: no address<br>tried 2026-12-25: read the Mac's function (0x83320): it has no trace of the 11 bytes. untried: a local made from the size, -size or size * 2

## adventure_events_set_owner

- **tried** `t_adventure_event_set_owner::t_adventure_event_set_owner(t_army *, int)`<br>adventure_events_set_owner.cpp; 0xc3 bytes, there 0xca; 4 calls; ?; clue: constant; unchanged in: no address<br>tried 2026-12-25: m_is_valid = true; in front of m_object_id makes it equal (0xca, 4 calls), as would any one bool member; not equal are an int const, an int local and m_unknown_34 = 0. Nobody calls the constructor in Complete, and neither 1.0 nor the Mac has it, so which member it was cannot be told and it is not in the source; untried: none

## adventure_sounds

- **ideas** `handle_adventure_sound_minimization(bool)`<br>adventure_sounds.cpp; 0x2a9 bytes, there 0x2b1; 28 calls; ?; unchanged in: 2.2<br>read 2026-12-25: a release of January 2003 stores nothing behind the loop either; untried: nothing left but a debug-only statement of 8 bytes

## adventure_spell_effect

- **ideas** `t_adventure_animation_spell_effect::on_idle()`<br>adventure_spell_effect.cpp; 0xd1 bytes, there 0xf9; 11 calls; ?, registers; clue: constant; unchanged in: 1.1 and 2.2<br>tried 2026-12-25: eight forms on copies: int delay = get_frame_delay() gives the +2 in front of on_move_begin, but its local makes the prologue 4 shorter, so the head then wants 21 bytes, not 17; m_start_time = 0 behind on_move_end gives the +10 there; a static bool set behind m_frame = frame gives the +7; if (m_frame &lt; 0) return or a test of m_start_time at the head: 3 short of 17; a static bool tested there: 1 short; an else behind finish(): too long. The release of January 2003 has our code but for the order of two stores, so nothing of this stands in a release; untried: a head of 21 = one test of a member (14) and one constant into a member or local (7); a member beyond 0x80 of the class; the +4 behind finish

## army_dialog

- **tried** `t_army_dialog::validate_graveyard_drag_drop(const t_creature_array_window::t_drag_drop_validate_data &, bool &)`<br>army_dialog.cpp; 0x184 bytes, there 0x1cc; 14 calls, there 18; frame, ?; clue: local; unchanged in: 2.2<br>tried 2026-12-25: not looked at in this round; untried: nothing new

## army_dialog_base

- **ideas** `t_army_dialog_base::create_skill_icons()`<br>army_dialog_base.cpp; 0x544 bytes, there 0x541; 49 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: nothing by me; untried: names of the locals by their place

## army_dialog_garrison

- **tried** `t_army_dialog_garrison::get_artifact_pile_position(t_adv_map_point &, t_counted_ptr<t_adv_artifact_pile> &)`<br>army_dialog_garrison.cpp; 0x29f bytes, there 0x2bb; 11 calls, there 12; ?; clue: assertion; unchanged in: 2.2<br>tried 2026-12-25: 24 conditions for one assertion more in front of the question for the army: it is an assertion on a line below 128 whose test has 8 bytes, two locals compared or the first member of a reference parameter with 0 (position.row == position.column is equal); which it was is not known, so it is left out; untried: none

## army_mover

- **ideas** `t_army_mover::enter_new_square()`<br>army_mover.cpp; 0x546 bytes, there 0x822; 42 calls, there 69; ?, frame, registers; unchanged in: 2.2<br>tried 2026-12-25: nothing by me; untried: the third point as the start of the step in front of the difference, or a point that a cut debug message used

## attackable_obstacle

- **ideas** `t_attackable_obstacle::place(t_battlefield &, const t_map_point_2d &)`<br>attackable_obstacle.cpp; 0x1a2 bytes, there 0x1b7; 17 calls; ?; unchanged in: 1.1 and 2.2<br>tried 2026-12-25: about 80 forms: 2002 has 18 bytes more, 9 in each half, and the three old releases have the code of Complete, so one text gives both. % 2 with the sign has the length of 2002 but not the code of Complete in any spelling (alone, != 0, == 1, > 0, bool(), !!); % 2u, unsigned % 2, a short or a char around the quotient are exact but 3 or 6 bytes short in each half; the rest of the division in an int of its own with size.column >>= 1 on a line of its own has the length, not the code. Equal and exact is only short(quotient) & 1 with center.column = cell.column and center.column += size.column >> 1, which nobody would write; so its bytes are 3 for a narrow type and 6 for a sum in two steps. untried: a type of its own for the quotient (a function of the program that returns bool), the sum in two steps with another test of 3 bytes

## beastmaster_hut

- **tried** `t_beastmaster_hut::activate_trigger(t_army *, const t_adv_map_point &, t_direction, t_adventure_frame *)`<br>beastmaster_hut.cpp; 0xa74 bytes, there 0xa74; 106 calls; signature; unchanged in: 2.2<br>tried 2026-12-25: nested if around the learning; the rest are signatures: learn_skill and update_class had a bool more in 2002, ok_dialog one less; compiled with them: equal to 1.0 of 2002; 1.1 has two size() of the library's vector in the other order, not known why; untried: none

## bink_wrapper

- **ideas** `t_bink_wrapper::write(std::streambuf &) const`<br>bink_wrapper.cpp; 0x10e bytes, there 0x257; 11 calls, there 13; ?; clue: constant; unchanged in: no address<br>read 2026-12-25: the body is a placeholder of ours. 2002 has 0x257 bytes and 13 calls at 49 90 96 c2 e3 f2 133 195 1b5 1dd 1fa 22e 24d, the end is a, so it has no object with a destructor; no version of the game has it. Not looked at in this round; untried: the text rb and the order of the first use (fopen, ftell, fread here first) give fopen(c_str(), rb), fseek, ftell; 0x47 bytes between the first two calls and 6 between the next two look like a branch between two names or a check of an assertion in front of fopen; then a loop over a buffer, as in the copy functions of resource_file, compared call by call

## bitmap_group_window

- **ideas** `t_bitmap_group_window::set_bitmaps(const t_cached_ptr<t_bitmap_group> &, int)`<br>bitmap_group_window.cpp; 0x183 bytes, there 0x18f; 22 calls; frame; unchanged in: no address<br>read 2026-12-25: never called in Complete. +12 behind point = ... top_left() not explained: a copy of a point has this length; untried: every form

## bitmap_layer

- **ideas** `draw(t_screen_rect, t_abstract_bitmap<unsigned short> &, t_screen_point, const t_screen_rect &, const t_bitmap_row *, const unsigned char *, const unsigned short *, const unsigned char *, const unsigned char *)`<br>bitmap_layer.cpp; 0x8b4 bytes, there 0x8c1; 30 calls; ?, frame; clue: constant, param; unchanged in: 2.2<br>tried 2026-12-25: not Complete's change but the branch's: March and July 2002 have our code, January 2003 another. tried 2025-12-25: seven heads of the row loop with six of the two pixel loops, 42 forms: for (int y = height; y; y--) gives the 7 bytes in front of the first alpha_blend16, the others miss. Left: 6 in front of the last one, the length of one local copied into another; untried: such a copy in the block of the odd pixel (dest_ptr or alpha_ptr), to be read from the program of January 2003 at 0x576240

## carryover_data

- **ideas** `t_carryover_data::add(const t_artifact &, t_player_color)`<br>carryover_data.cpp; 0x86 bytes, there 0x39; 4 calls, there 3; other parameters in 2002; ?; unchanged in: -<br>read 2026-12-25: 0x5bcb20: reference to the element of m_artifacts; untried: every form

## carryover_hero

- **ideas** `t_carryover_hero::preplacement(t_adventure_map &, int)`<br>carryover_hero.cpp; 0x100 bytes, there 0xe8; 8 calls; ?, frame; unchanged in: 2.2<br>read 2026-12-25: early returns as in 2002. Equal there with a number of the map that is 0, then a bool function with one argument of the size of pass, and get_carry_in_data; the names of the first two cannot be told from the bytes; pass is asked only by Complete; untried: every form

## castle_gate

- **tried** `t_castle_gate::t_castle_gate(t_battlefield &, const t_combat_object_model_cache &, t_town_type)`<br>castle_gate.cpp; 0x19a bytes, there 0x1b3; 7 calls, there 8; other parameters in 2002; ?; unchanged in: 2.2<br>tried 2026-12-25: 2002 took the town and asks it for its type, k_town_none without one; compiled so: all 8 calls, left 2 bytes in front of get_type(); untried: none

## combat_path_finder

- **ideas** `t_combat_path_finder::generate_paths()`<br>combat_path_finder.cpp; 0x856 bytes, there 0x856; 31 calls; ?, registers; unchanged in: -<br>tried 2026-12-25: with (direction & 1) + 2 as a local in the second branch for an attack 2 bytes less, with that local used only in the test 4 more; old_data.cost >= movement + 1 gives the 3 bytes, but nothing speaks for that text. left: 3 bytes more in 2002 between the test of is_obstacle and the second push. untried: a constant of the game added to old_data.cost or movement there, whose value Complete changed to 0. before: compiled with get_direction_offset(direction) for the table, a cost of 16 bits, and attack_distance and is_in_attack_reach set before the cost in both parts for an attack: equal but for these 3 bytes. The table, the 32 bits and the order are those of Complete

## combat_path_finder_base

- **ideas** `t_combat_path_map::mark_obstacle(const t_combat_object_base &, const t_combat_path_blockage &)`<br>combat_path_finder_base.cpp; 0x20c bytes, there 0x239; 15 calls, there 17; ?; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: the call with 29 bytes in front and 3 behind may be no assert but an answer kept in a local, as in the destructor of t_adventure_object_cache_manager (3 bytes behind = mov [local], eax): count the dwords of the prologue first

## compressed_filter

- **ideas** `t_deflate_filter::overflow_compress(int)`<br>compressed_filter.cpp; 0x1ae bytes, there 0x1af; 17 calls; ?; unchanged in: 1.1 and 2.2<br>tried 2026-12-25: all changes of one statement (turned sums, names for parts): nothing nearer. untried: the last setp with a pointer of its own for its end

## convert_16_bit

- **ideas** `set_pixel_masks(unsigned short, unsigned short, unsigned short)`<br>convert_16_bit.cpp; 0x2ed bytes, there 0x307; 8 calls; constant, ?, registers; unchanged in: 2.2<br>read 2026-12-25: a release of January 2003 makes the same 21 stores as Complete and none to the three variables, so setting them is of 2002 alone; it counts bits only twice, Complete three times (num_blue is not there); untried: the two shifts set from the second and the third count, where Complete adds them up and drops num_blue

## creature_array

- **ideas** `t_creature_array::check_hero_levels(bool)`<br>creature_array.cpp; 0x179 bytes, there 0x150; 13 calls, there 9; signature, ?; clue: local; unchanged in: 2.2<br>not looked at 2026-12-25; untried: names for the counted stack in front of the loop

## creature_array_window

- **ideas** `t_creature_array_window::swap(t_creature_array_window *)`<br>creature_array_window.cpp; 0x31b bytes, there 0x20e; 29 calls, there 19; ?, registers; unchanged in: -<br>tried 2026-12-25: read only; untried: a question about the other window in front of the loop (0x15 bytes without a call)

## creature_bank

- **tried** `t_creature_bank::set_reward()`<br>creature_bank.cpp; 0x265 bytes, there 0x264; 14 calls; ?; unchanged in: 1.1 and 2.2<br>tried 2026-12-25: 2002 has one byte less behind the last call: 8 bytes up to __chkesp, ours 9 (the store 2, two pops, add 3, cmp 2). 8 cannot come from a store through the returned reference: its value needs a second saved register beside EDI, and then there are two pops; three pops and no store occur in the debug build only where a function catches something. Compiled without success: -=, *=, /= then *=, the rest subtracted, the gold or the units in a local, a reference or a pointer to the gold, the factors exchanged, the sums set to 0 in one statement, an if, a loop or a return round the last statement. The Mac (0x278af0) loads and stores the gold once, with the arithmetic of ours; untried: none

## creature_info_window

- **ideas** `t_creature_info_window::t_creature_info_window(const t_screen_point &, const t_creature_array *, t_skill_mastery, t_layout, t_window *)`<br>creature_info_window.cpp; 0xbba bytes, there 0xbae; 106 calls, there 108; frame, class, ?, registers; unchanged in: 2.2<br>tried 2026-12-25: not looked at in this round; untried: the three points of the note below with other names, and the one in the loop declared at the top

## default_artifacts

- **ideas** `get_definitions(int &)`<br>default_artifacts.cpp; 0x498b bytes, there 0x3c4c; 879 calls, there 740; ?; unchanged in: -<br>read 2026-12-25: read twice: compared with the texts of the artifacts; a hero without the skill gets less than Basic from three of them; two wands differ; untried: every form

## dialog_booty

- **ideas** `t_dialog_booty::update_booty_display()`<br>dialog_booty.cpp; 0x2fa bytes, there 0x2f4; 28 calls; frame; unchanged in: 2.2<br>tried 2026-12-25: names.py: each local in each of the 16 places, one local more of 4 to 64 bytes, one variable used twice: none is nearer; untried: t_artifact without one member (the frame of 2002 is one dword smaller)

## dialog_campaign

- **ideas** `t_scenario_dialog::pause_clicked(t_button *)`<br>dialog_campaign.cpp; 0x1a7 bytes, there 0x15d; 16 calls, there 14; ?; unchanged in: offsets in 2.2<br>tried 2026-12-25: not looked at in this round; untried: the code of 1.1 of July 2002 read beside it, which settled t_kingdom_overview_window::close_click

## dialog_combat_creature

- **ideas** `t_dialog_combat_creature::create_stats_text(const t_combat_creature *)`<br>dialog_combat_creature.cpp; 0x14b9 bytes, there 0x14e7; 199 calls, there 201; ?, frame; unchanged in: 2.2<br>tried 2026-12-25: not looked at in this round; untried: the same place read in 1.1 of July 2002

## dialog_file

- **ideas** `t_dialog_file::create_buttons(t_window *, t_screen_point)`<br>dialog_file.cpp; 0x1031 bytes, there 0xf9a; 146 calls, there 138; ?, frame, registers; clue: param; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of position and layer with the second point in the form

## dialog_garrison

- **ideas** `t_dialog_garrison::create_garrison_window()`<br>dialog_garrison.cpp; 0x141f bytes, there 0x1385; 178 calls, there 175; ?, registers, signature; unchanged in: -<br>tried 2026-12-25: read only: 11 bytes without a call are a comparison of two locals of which one lies beyond 0x80 (3 + 6 + 2); untried: that, in front of select_first()

## dialog_marketplace

- **ideas** `t_dialog_marketplace::market_material_clicked(t_button *, int)`<br>dialog_marketplace.cpp; 0xc0 bytes, there 0xd7; 8 calls, there 9; ?; unchanged in: 2.2<br>tried 2026-12-25: read with 1.0 and 1.1, which have the code of Complete: the call leaves nothing in a release; the linker map has one inline member of the dialog, can_buy(), which has no effect; untried: if (m_market_selected) can_buy(); (its 18 bytes fit)

## dialog_teleporter_entrance

- **tried** `t_dialog_teleporter_entrance::init_dialog(t_level_map_point_2d_list, std::vector<std::string>, int, const std::string &, const std::string &)`<br>dialog_teleporter_entrance.cpp; 0x184f bytes, there 0x18d3; 225 calls, there 226; other parameters in 2002; frame, class and frame, ?; unchanged in: -<br>tried 2026-12-25: exact with both; compiled with t_adventure_frame* as the first parameter, without `point`, and with the offset computed for each map in the loop from two calls that fit width() and height(), (a - rect.width()) / 2: 226 of 226 calls. Left: places of variables in the frame, and what the debug build sets in front of the loop's sprintf, 40 bytes, as four numbers would have. Complete has `point` at the head of the function: every other form tried falls to 80..87; untried: none

## draw_terrain

- **ideas** `enumerate_tile_points_within_screen_rect(t_map, int, const t_screen_rect &, const t_screen_point &, t_func)`<br>draw_terrain.h; 0x3c3 bytes, there 0x3e0; 21 calls; ?, frame; unchanged in: 2.2<br>not looked at again 2026-12-25; untried: only places of locals in the frame differ: compute which locals lie near and far in 2002, then try their names and scopes

## estimate_outcome

- **ideas** `get_outcome_text(t_creature_array &)`<br>estimate_outcome.cpp; 0x240 bytes, there 0x254; 22 calls, there 23; frame, ?; clue: local; unchanged in: 2.2<br>not looked at 2026-12-25; untried: nothing, the call that nobody reads leaves no trace

## external_string

- **never** `t_external_string::load_all()`<br>external_string, file not known; 0xee bytes, there 0x1be; 12 calls, there 19; ?, frame, registers; unchanged in: no address

## font

- **ideas** `t_font::wrap_text(t_string_vector &, const char *, int) const`<br>font.cpp; 0x41e bytes, there 0x423; 43 calls; frame, registers; clue: param; unchanged in: 2.2<br>tried 2026-12-25: int new_width = line_width beside gap, new_width += gap + word_width, if (new_width &lt;= width) line_width = new_width: equal to 2002, 99.66 in Complete, one pair of instructions, in 20 orders and places of the declarations; with gap as the sum 98.13; untried: gap or trailing_space as another variable in the two loops

## game_window

- **ideas** `t_window::open(const t_screen_rect &, t_window *)`<br>game_window.cpp; 0xcb bytes, there 0xe6; 8 calls, there 9; frame, ?; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: 28 forms in the branch of the first is_open(), where 0x1a bytes are wanted: assert with a false constant (0, false, NULL, !true, 0 == 1, this == 0, sizeof == 0, 0 && "x") +6 each, assert(!"x") +9, assert("x" && 0) +15, assert(0.0) +19; _assert(text, file, line) called directly has the bytes, but would stay in a release; assert(!is_open()) alone has them too, then 2 bytes too few in front of the counted pointer and no return; assert first and the test behind it: one call too many; bool open = is_open(): 0x20 and 0x1e; an unused bool explains only the +7 of the frame. A release of January 2003 tests is_open() there and returns, nothing else. Not a call through an import (it would save esi: +8) and not a throw; untried: a debug macro of the project with a local of its own

## gateway_base

- **tried** `t_gateway_base::teleport_army(const t_gateway_base &, t_army *, t_adventure_frame *, bool, const std::string &, t_handler_1<t_army *>)`<br>gateway_base.cpp; 0x1176 bytes, there 0x10b2; 199 calls, there 191; frame, signature, ?; unchanged in: 2.2<br>not looked at 2026-12-25 in the round for the forms of 2002; untried: none

## get_artifact_damage_modifier

- **ideas** `get_artifact_damage(const t_hero &, bool, std::vector<int> &)`<br>get_artifact_damage_modifier.cpp; 0x8d bytes, there 0x94; 6 calls; ?; clue: constant; unchanged in: 2.2<br>read 2026-12-25: not explained: 7 bytes more in 2002 between the constructor of the visitor and accept, as long as one store of a constant; untried: every form

## heroes4

- **ideas** `-::t_game::initialize()`<br>heroes4.cpp; 0x10b6 bytes, there 0xbc8; 174 calls, there 124; ?, registers, frame, signature; unchanged in: -<br>26 December: = for desktop_size and a t_window* for the animated cursor: exact, cost 2769 (2766 with a t_animated_window*, which is too little)

## memory_buffer

- **tried** `t_memory_buffer::merge_buffers_for_read()`<br>memory_buffer.cpp; 0xc6 bytes, there 0xc9; 10 calls; frame; clue: local; unchanged in: 2.2<br>tried 2026-12-25: left: 3 bytes in the prologue, one local of 4 bytes more in 2002 that nothing reads, which one cannot be told; all 10 calls and the other distances equal; compiled: the 10 calls agree, left one difference of 3 bytes, a place in the frame; untried: none

## metatile_map

- **tried** `t_metatile_map::t_impl::t_impl(const t_abstract_tile_map &, long)`<br>metatile_map.cpp; 0x2db bytes, there 0x2d6; 14 calls; ?; unchanged in: 2.2<br>tried 2026-12-25: ours is 5 bytes longer at the head of the inner loop, between operator[] of the row and get_row_bounds. Compiled without success: a named end, row * k + k, std::min, the tests exchanged, the two stores exchanged, a counter of its own, a division. The debug branch had another text there: the Chinese edition keeps the first tile of the row in a variable; 1.0, 1.1 and Complete have ours; untried: none

## new_map_dialog

- **ideas** `t_new_map_dialog::t_new_map_dialog(t_window *, bool)`<br>new_map_dialog.cpp; 0xb45 bytes, there 0xad9; 112 calls, there 108; ?, frame; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: one variable less or more that is only declared: names.py tells which sizes fit (32 to 48 bytes)

## new_map_options_dialog

- **ideas** `t_new_map_options_dialog::create_controls()`<br>new_map_options_dialog.cpp; 0x3055 bytes, there 0x3079; 450 calls; frame, class, ?; unchanged in: -<br>tried 2026-12-25: not looked at in this round; untried: a search over the names of all locals at once (help_block, player_point and the 14 rectangles)

## ownable_garrisonable_adv_object

- **ideas** `t_adventure_map::is_land(const t_level_map_point_2d &) const`<br>adventure_map.h; 0x31 bytes, there 0x73; 3 calls, there 5; ?, registers; unchanged in: no address<br>tried 2026-12-25: counted: all four distances behind get_adv_tile are those of the body with tile and terrain. In front of it stand 30 bytes that fill the frame or set something, and no number of unread locals gives 30: it is five places and one local set to a constant (23 + 7) or six places and a bool set (26 + 4). is_river has the same length. untried: bool result = true at the top with one more unread local; int const k in the function

## play_combat_animation

- **ideas** `t_play_combat_animation::t_play_combat_animation(t_combat_creature &, t_direction, t_combat_actor_action_id, bool)`<br>play_combat_animation.cpp; 0x245 bytes, there 0x214; 23 calls, there 21; ?; unchanged in: -<br>read 2026-12-25: nothing compiled; untried: the names of the two functions out of the creature's functions without arguments that 2002 has and Complete lacks

## play_combat_flight

- **ideas** `t_play_combat_flight::compute_next_waypoint()`<br>play_combat_flight.cpp; 0x552 bytes, there 0x59f; 32 calls, there 37; ?, frame, registers; unchanged in: 2.2<br>read 2026-12-25: nothing compiled; untried: which locals of the sums lie near and far in 2002 (the 12 bytes are four times 3)

## random_town

- **ideas** `t_random_town::preplacement(t_adventure_map &, int)`<br>random_town.cpp; 0x332 bytes, there 0x34d; 33 calls, there 34; ?, registers; unchanged in: 2.2<br>tried 2026-12-25: nothing new. 2002 hands the result of get_alignment() to a function (15 bytes). untried: which function

## run_combat

- **tried** `run_combat(t_combat_context &, bool, bool)`<br>run_combat.cpp; 0xe0a bytes, there 0x9ba; 131 calls, there 105; ?, frame, registers, signature; clue: constant; unchanged in: 2.2<br>tried 2026-12-25: compiled without Complete's part (escape data, timer, loop over the armies, question to the other player, difficulty): the statements in front, both quick branches and the end equal 2002 but for places beyond 0x80; the test of a human player stands written out twice there, as here now; left: the network game, 27 calls between ~t_simulated_combat and the window, which Complete replaced; not written out; untried: none

## sanctuary

- **tried** `-::t_dialog_sanctuary::t_dialog_sanctuary(t_adventure_frame *)`<br>sanctuary.cpp; 0xbf6 bytes, there 0xbce; 106 calls, there 105; other parameters in 2002; ?, registers; unchanged in: -<br>tried 2026-12-25: compiled without the base t_adventure_frame_listener: all 105 calls at the distances of 2002; untried: none

## scale_bitmap

- **ideas** `draw_scan_line(const t_bitmap_layer_24 &, int, t_int_pixel *, int, int)`<br>scale_bitmap.cpp; 0x30a bytes, there 0x34b; 9 calls, there 10; ?; clue: assertion; unchanged in: 2.2<br>tried 2026-12-25: about 45 forms of the loop (locals for the pixel, the weight and the sums, an assert or a helper at alpha_weight, the first read as palette[*data++], loops of other kinds), none gives the call that 2002 has 0xdb behind get_alpha_mask and 0x167 in front of the end; 65 bytes and this call are left. 1.0 of March 2002 has exactly our code (0x38ea90, the same options), so the rest leaves nothing in the release. The only sum without a rest: directly behind alpha_weight = weight * alpha a call with two references, one of them to a constant (0x14 in front, 8 behind), whose result nobody reads, and 37 bytes of statements in front of it; untried: std::_cpp_max or _cpp_min of each local there with 0, 1 and 255, together with an assert and copies of 17 bytes

## score_computer

- **ideas** `get_rank_creature(int, int)`<br>score_computer.cpp; 0x146 bytes, there 0xbc; 15 calls, there 3; ?; unchanged in: -<br>not looked at 2026-12-25 in the round for the forms of 2002; untried: every form

## script_change_owner

- **ideas** `t_script_change_owner::execute(const t_script_context_army &, t_counted_ptr<t_script_action_execution_context> &) const`<br>script_change_owner.cpp; 0x70 bytes, there 0xcf; 5 calls, there 8; other parameters in 2002; ?; unchanged in: -<br>tried 2026-12-26: 175 forms with three assertions about the fields of the context: 2002 has three in front of get_owner_color(), the first with 9 bytes more than assert(context.army != 0) has, as `if (context.army != 0)` or `&&` with a second pointer, the second as that one, the third with 2 bytes more (a pointer behind a pointer, tested with 0); none is equal; untried: a third assertion about something that context.army points to, and the order of the fields of the context in 2002

## script_creature_action

- **ideas** `t_script_take_creatures::do_action(t_creature_array *, t_counted_ptr<t_script_action_execution_context> &) const`<br>script_creature_action.cpp; 0x2c8 bytes, there 0x201; 29 calls, there 20; other parameters in 2002; ?, registers; unchanged in: -<br>not looked at again 2026-12-25; untried: which free functions of 2002 take an army and give a bool (names in the debug map), and the program of January 2003 beside it

## script_display_text

- **ideas** `t_script_display_text::execute(const t_script_context_army &, t_counted_ptr<t_script_action_execution_context> &) const`<br>script_display_text.cpp; 0x29c bytes, there 0x13a; 35 calls, there 15; other parameters in 2002; ?; unchanged in: -<br>tried 2026-12-26: the form of the other four (see execute(t_script_context_hero const&)), with halt_movement() behind it: the calls from new to the sequence and from is_local() on agree. Left: one call in front of new, 13 bytes before it, and between the sequence and is_local() five calls (b e 16 7 8) for our three; untried: the map window as a local in front, which would be the call in front of new, and a second question to the map behind the sequence

## script_targeting

- **ideas** `execute_hero_script(t_hero_scriptable_event, const t_script_context_hero &, const t_creature_array *)`<br>script_targeting.cpp; 0x239 bytes, there 0x272; 17 calls, there 19; ?; unchanged in: 2.2<br>tried 2026-12-25: the end is a block, if (executed), as in 2002, and the assert of the army and the map is put in; exact with both. tried 25 December: a second assert with is_local_human() of the army makes it equal to 2002, but that is false for the army of a computer player, so it is out; untried: another function of the army without arguments that returns bool

## skill_choice_dialog

- **ideas** `t_skill_choice_dialog::t_skill_choice_dialog(t_hero &, t_window *, const t_adventure_map &)`<br>skill_choice_dialog.cpp; 0x2325 bytes, there 0x2345; 316 calls, there 317; ?, frame, registers, class; unchanged in: -<br>tried 2026-12-25: not compiled anew, read only: 2002 constructs two more objects without a destructor between name and handler (distances c b 8 c b), sets the handler behind help and hotkey, does not centre the window of the level, and help and font_height lie beyond 0x80 there; the present order is that of Complete's machine code. With the compiler of the Chinese edition 96.53, all calls right: only the inlined operator= of m_choices differs (x.size() before size() there), the hash of the operands decides; no declaration, local or later statement turns it; untried: the two objects as points or rectangles of the window that nobody reads, as t_screen_point was in t_spell_displacement::get_cursor, and names of the locals by the hash of the name

## sorted_clip_list

- **ideas** `quadnode_intersect_with_rect(t_quadtree_node &, t_screen_rect &)`<br>sorted_clip_list.cpp; 0x41 bytes, there 0xb1; 0 calls, there 3; ?; unchanged in: no address<br>read 2026-12-25: 2002 has two calls more in front of the comparisons; not known which. The first Chinese edition (1.1) already has the same four comparisons as Complete in insert_rect_into_tree, so the calls leave nothing in a release build; untried: every form

## split_creatures_dialog

- **tried** `t_split_creatures_dialog::t_split_creatures_dialog(t_creature_type, int, int, t_adventure_frame *, int, int)`<br>split_creatures_dialog.cpp; 0xe17 bytes, there 0xd7c; 129 calls, there 123; other parameters in 2002; ?, frame; unchanged in: -<br>tried 2026-12-25: exact with both; compiled with the parent window in place of the frame, without the listener and the interruption, and with add_text(format_string(...), "title") as the title: all 123 calls. Left: three times 3 bytes for the temporary with "title", which lies less than 0x80 from ebp there; untried: none

## stationary_combat_object

- **ideas** `t_stationary_combat_object::place_during_read(t_battlefield &)`<br>stationary_combat_object.cpp; 0x8c bytes, there 0xcc; 7 calls, there 11; ?; unchanged in: offsets in 1.1 and 2.2<br>tried 2026-12-25: all changes of one statement: nothing nearer. 2002 has 10 7 1d d behind place_object: two calls of which the second takes the answer of the first, an assertion on its result. untried: the functions of the battlefield that return a bool about an object, each with the question about the place in front

## summon_obstacle

- **ideas** `-::t_summon_smoke::impact(t_counted_ptr<t_combat_creature>, t_map_point_2d)`<br>summon_obstacle.cpp; 0x50f bytes, there 0x515; 56 calls; frame; unchanged in: 2.2<br>tried 25 December by the search tool: only a local that nothing reads (int or bool) gives the size of 2002, and with it Complete's code is another one, so it is not in the source; untried: a local of 4 bytes that both have, for example a copy of a parameter

## town_list_window

- **ideas** `t_town_list_window::update()`<br>town_list_window.cpp; 0x45c bytes, there 0x47a; 49 calls; ?, frame; unchanged in: offsets in 2.2<br>tried 2026-12-25: read with 1.x, whose code is the same up to the first call: so what 2002 has there leaves nothing in a release; untried: count = 0 in front of position (then 20 bytes in front and 10 behind, 20 is if (m_map == 0) return;), int x = m_a + m_b of two far members (27 bytes)

## transition_calculator

- **ideas** `-::clamp_to_map(int, const t_screen_point &, t_map_point_2d &)`<br>transition_calculator.cpp; 0x1de bytes, there 0x1fc; 0 calls; ?; unchanged in: 2.2<br>tried 25 December by the search tool: only three fillers together (a bool that nothing reads, 2 as an int const, one comparison in a bool) have the length of 2002; fitted, so not in the source; untried: the text of the program of January 2003

## transition_mask

- **ideas** `t_transition_mask::create(int)`<br>transition_mask.cpp; 0x8a bytes, there 0x86; 4 calls; frame; unchanged in: no address<br>read 2026-12-25: dead in retail; -4 in front of operator delete is a frame of four places, ours has three; none of 126 forms has it; untried: every form

## turn_duration_timer

- **ideas** `t_turn_duration_timer::on_idle()`<br>turn_duration_timer.cpp; 0x99 bytes, there 0x49; 7 calls, there 3; ?; unchanged in: 2.2<br>read 2026-12-25: nothing compiled; untried: the prologue counted first; two calls with 0x29 bytes in front may be a test of a counted pointer or of the frame, not the time

## Doubt: called a change of Complete, but 1.1 has the code

In 10 of the 1,060 functions that Complete changed by their notes, the program of July 2002 has Complete's code to the byte. So the release did not change. Either the difference leaves no trace in a release, as an assertion or a test that the call makes itself, or the branch of 2002 changed the function and Complete does not descend from that, or the form is ours to find.

- `t_adventure_enemy_marker::t_adventure_enemy_marker(t_adventure_map &)` (adventure_enemy_marker): 2002 has a member with a constructor at the start of the class; Complete's object proves that it is gone; compiled so: equal
- `t_adventure_event_update::write(std::streambuf &)` (adventure_events_update): m_has_new_model is Complete's, else equal to 2002; compiled so: equal
- `t_army_mover::activate_trigger()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_enemy_army_attack::on_end()` (army_mover): compiled without the counted pointer for m_window (a plain pointer in 2002): equal
- `t_combat_path_finder_base::get_path(t_map_point_2d, t_combat_path &)` (combat_path_finder_base): compiled without the 32 bits of the cost: equal
- `t_inflate_filter::underflow_compress()` (compressed_filter): compiled with continue at the end of the branch that inflates in place of the break behind m_at_end = true: equal. Complete has the break (74.86 with the continue)
- `t_image_sequence::t_image_sequence(const t_image_sequence_24 &, const t_screen_point &)` (image_sequence): compiled without caluate_frame_rect_lists(), which is Complete's: equal, 20 calls
- `t_new_map_line::~t_new_map_line()` (new_map_dialog): made by the compiler; Complete's code proves the members of the class
- `t_resource_file_dir::allocate(int, int)` (resource_file_dir): changed: compiled with the second condition i->m_length &lt; offset + length in the loop, which Complete no longer has, and is_used_up == true in the last test: equal, 16 calls; without the == true one byte is left
- `-::t_sound_player::get_volume() const` (sound): changed: compiled with another body that has the length of 2002: 0 when nothing plays, then DirectSound is asked for the volume, and one of two constants is the result, depending on a comparison with a large constant: equal. Which constants is not known; the game keeps the volume itself

## Made by the compiler

Destructors, copies and `=` have no text. A member or a base that Complete has more, or fewer, changes them; the reason goes into `config/reviews/debug_map.tsv`, cause `calls` or `size`.

| Function | Unit | Calls | There | Bytes | There |
| --- | --- | ---: | ---: | ---: | ---: |
| `t_hero::t_hero(t_hero const &)` | hero | 17 | 15 | 1306 | 1264 |
| `t_hero_carryover_data::t_hero_carryover_data(t_hero_carryover_data const &)` | carryover_data | 6 | 6 | 499 | 496 |
| `t_map_header::operator=(t_map_header const &)` | campaign_file_header | 8 | 8 | 507 | 480 |
| `t_script_artifact_action::t_script_artifact_action()` | script_artifact_action | 3 | 3 | 104 | 128 |
