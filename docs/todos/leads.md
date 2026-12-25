# Leads

What somebody found on the way and did not follow to its end. A lead about one function is not here: it stands in the note of the function
([forms of 2002](debug-forms.md), `config/inlines/read/`). A row goes away when its question is answered; the answer goes where it
belongs, to the function, the table or the page. "Tried" also names what gave nothing, so that nobody does it again.

"2002" is the debug build of 28 October 2002, of which only the linker map exists. "January 2003" is the Traditional Chinese program of
the 1.x versions, made for release from the same branch as that debug build. 1.0 to 2.2 are the other
[old versions](../reference/retail-versions.md).

## Forms of 2002

| What | Why it is worth it | Tried | Next step |
|---|---|---|---|
| **The program of January 2003 as a reader for the branch of 2002.** Functions that are one and the same in 1.0, 1.1 and Complete, but other code in January 2003 | The branch changed them, and here the change can be read as code; the map shows it as lengths only | Read: `t_window::open`, `on_idle` of the spell effect, `ai_value_of_magic_skill_increase`, `handle_adventure_sound_minimization`, `set_pixel_masks`, `on_terrain_changed`. In none of them stands what 2002 has more, so that is an assertion, a dead local or something for the debug build alone | Read `set_text` 0x559760, `get_ai_move_value` 0x5f8f40, `get_best_class` 0x737df0, the constructor of `t_metatile_map::t_impl` 0x794c80, 0x78c490, `add_artifact` 0x86d9f0, `merge_with_existing_data` 0x485430; and the two largest open ones, `update_event_buffer` (18 calls) and `build_carry_out_data` (58 calls) |
| Functions without a partner in January 2003 | The pairing by code failed there, not the function: `place_obstacle`, `mark_obstacle`, the whole of combat_obstacle_placer | Nothing | Pair them by their neighbours: the units stand in the same order in both programs |
| **A note "Complete's own change" at a function that 1.1 has with Complete's code** | The change cannot be Complete's. It can be the branch's, or the form is ours to find: `get_class_weight` was such a note, and `if (x >= k) continue;` with the expression written twice was the answer | One function | `homm4 sema open` marks them, see "doubt" on [the page](debug-forms.md) |
| Dead locals in our source whose only witness is a number of bytes | Two other names, or `for (int ...)`, can give the same bytes. One such local, 15 bytes in `find_nearby_space`, was invented and is out again | A text search found 175 locals with "never read" or "never used" beside them. Those with a constructor or a call have that as a witness. 27 have none, [listed below](#dead-locals-without-a-witness) | For each: 3 bytes for every use of a variable that can lie beyond 0x80. Try names and scopes first (`homm4 sema frame`), and take the local out where they are enough |
| A difference spread over many places of the frame can be the name of ONE large local | It lies in front of all others or behind them by its name. `stream` for `filter` settled `read_object_from_state_cache` and `create_replay_map`, `map_point` and `frame_point` settled `create_quests_windows` | These three. `choose_next_month_creature` does not yield to it, four names at least | The rows with "places in the frame" or "beyond 0x80": first `t_adventure_map::read` (18 bytes, `i`), `write` (12, `point`), `read_from_map` (12, the counter) |
| Open distances of one function are nearly independent | Measure each form alone, add the differences up on paper, and compile only the sums that fit. The constructor of `t_threat_footprint` was open after 156 single forms and fell with 28 | One function | Try it wherever two or more distances are open. `homm4 sema forms` prints the differences of each form |
| "An object of a class that is not known", or "20 bytes of arguments" | An argument from a variable takes 4 bytes, a zero 2. Count them, and look in `symbols/shapes.tsv` for a constructor with that many: `t_script_combat::do_action` had a `t_script_context_army` | One function | The rows whose note says so |
| "One call without arguments that we do not know", 8 or 12 bytes behind a call that gives a pointer | It can be the constructor of a named local that nothing uses, as `offset` in `t_spell_displacement::get_cursor` | One function | The rows whose note says so |
| A function of 2002 has a parameter more than ours and some calls more | The calls can be an assertion on that parameter: `on_terrain_changed` of the small map was equal with it | One function | Write the parameter into the declaration of the trial, then assert its range |
| A call without a condition, with three constants, taken off behind it: `t_game_window::open` (12 bytes) | Either a function that only the debug build has, or an answer kept in a local, which looks like a call with an argument; that settled the destructor of `t_adventure_object_cache_manager` | Read by its bytes; no assertion, since it may throw | Look for the same bytes, 5+5+5 or 5+5+2, in front of calls that ours lack |
| `x % 2` in 2002, `& 1` in every release (`t_attackable_obstacle::place`) | The same puzzle can stand elsewhere | About 80 forms, see its note | An inline question for an odd number, `bool` or `int`, with its own size in 2002 |
| The constant 0.01f of adventure_ai | 2002 lists it with this object, ours does not use it | Not found where it stands | A place where ours has `/ 100.0f`, or a sum of two constants |
| Calls more in 2002, but one code in 1.0, 1.1, January 2003 and Complete | They are messages, checks or `#ifdef _DEBUG`: seven calls in `t_town::initialize`, one in `t_adv_altar::select_skill_for_computer`, 27 bytes in `t_town_list_window::update` | Only these three | They can be closed as such, if the note names the bytes |
| The member that Complete has more hides in other functions | `t_player_setup` without `network_id`: 12 bytes in each copy, 4 of the frame for each temporary. `t_saved_game_header` before version 48: three fields below 128 instead of above, 3 bytes for each use | Explained `operator=`, the copy constructor, `start_tutorial`, `read_saved_game` | Other readers of the two: adventure_map, saved_combat, new_map_options_dialog. Take the member out in a trial header first |
| Functions of 2002 with other parameters that stand in another unit than ours, so that the tool does not pair them | Never compared | Nothing | `t_abstract_combat_ai_spell_action` (constructor), `t_turn_duration_timer` (constructor, 65 bytes, 2 calls), `~t_saved_combat` (not virtual there), `t_abstract_script_action::add_icons`, `t_creature_array_window::set_change_handler`, `get_charm` (combat_ai there, battlefield here), `sum_land_transitions`, `t_adventure_map::get_players` |
| Static objects: hero has 71 initializers and 2002 65, skill_choice_dialog 28 and 14, mass_spell 44 and 40 | Each one too many is a constant or a header in the wrong file, or came with Complete. LINK sees them | Counted | Name the 14 of skill_choice_dialog by their relocations, and look which header brings them |
| Names of locals by their place in the frame, where nothing else is left: `t_adv_prison`, `t_adv_sea_chest` and `t_adv_altar::activate_trigger`, `t_adv_treasure_chest::give_artifact`, `t_town::free_prisoners`, `display_growth_breakdown_window`, the constructor of `t_creature_info_window`, `t_dialog_caravan_creation::init_dialog` | It changes nothing in the program. The bucket of a name is proven, the word is not | Nothing for these | Only with a second witness for the word: the Mac program, the editor |
| Forms of 25 December that the Traditional Chinese program was not asked for: `execute_best_purchase`, `get_alignment_modifiers`, `move_current_army`, `get_sector` | An equal form should hold there, too | - | `homm4 second-target` for adventure_ai and adventure_enemy_marker |
| `std::_Tree::erase` differs from 2002 in 22 instances | Nothing: it is the library, 0x870 bytes and 136 calls here, 0x830 and 134 there, and Complete's is ours to the byte | - | Leave it. It stands here so that nobody counts it as open |

### Dead locals without a witness

`cell` in summon_obstacle; `controls` in new_map_options_dialog; `gate` and `s_half_cell_height` in battlefield; `battlefield` in
combat_creature (twice), combat_ai_ranged_area_action and teleport_ability; `total_cost` in castle_window and adventure_ai; `required`
in adv_obelisk; `offense_tactics`, `defense_tactics` and `loop_count` in ai_value; `object_type` in adv_object_strings;
`has_unaffected` in adv_temple; `k_growth_rate` in respawn_point; `artifact_count` in army_dialog_base; `is_computer_search` in
adventure_path_finder; `selected` in army_list_window; `is_visible`, `is_equal` (twice) and `next` (twice) in sorted_clip_list;
`result` in high_scores; `bonus` in army_info_window.

## Order of the headers

| What | Why it is worth it | Tried | Next step |
|---|---|---|---|
| `dig` 0x4ac160 (adventure_frame) lacks `mov esi, [esp+0x24]` at +0x5dc, 99.98. It is the only function of the program below 100 | It was exact until the two cheats for skills went in front of their users, which the map of 2002 proves. With either of their old declarations at the top of the file it is exact again: the file is short of one name in front of `dig` | The change of sound.h alone does not do it | A declaration, a type or a header that 2002 has in front of `dig` and ours lacks. No dummy declaration |
| `adventure_object.h` without `#include "creature_array.h"` | In 2002 adv_medicine_wagon did not see artifact.h through it: its `vector<t_artifact_type>::operator[]` stands in front of that of `t_artifact` | Built in 10 units, all exact; but then adventure_map has `t_counted_ptr<t_artifact_effect>::get` out of order | Find what uses that pointer early in 2002 |
| `adv_artifact.cpp` with adventure_ai.h in front of adventure_frame.h | Then the numbers of its initializers differ from 2002 by `<iostream>` alone | Not built | One line, build, `homm4 order adv_artifact` |
| Something completes `t_abstract_bitmap<unsigned short>` too late in bitmap_layer | The campaign editor has its `get_rect` in front of `t_shared_array<unsigned char>::operator=`, ours behind it | Nothing compiled | `homm4 debug-map bitmap_layer`, the rows with "order", then `--numbers bitmap_layer` |
| The numbers of the initializers over all units | They show a header too many or too few | `homm4 debug-map --numbers UNIT` for a few | All units, in a quiet hour |

## LINK and the functions that it dropped

LINK chooses among equal functions by an order that the dropped ones take part in. So a function that no program shows can still be
proven, by the choices that it explains. [`config/reviews/link-candidates.tsv`](../../config/reviews/link-candidates.tsv) has every
candidate with its size, its relocations, its place and an estimate.

| What | Why it is worth it | Tried | Next step |
|---|---|---|---|
| **A lost `not_implemented` in main_menu**, `{ ok_dialog("Not yet implemented."); }`; the name is ours | The only lost function of the newer units with a witness: the text pool of the Mac program has the text at 0x146741, nothing uses it, and the Mac's linker keeps the texts of functions that it drops | Four places are possible: in front of `new_game_clicked`, `start_campaign`, `start_scenario` or `start_tutorial`. At all four code, order and data of the unit stay the same. No Windows program has the text | The calculation of LINK's order with 0x140 bytes and 15 relocations, and with 0x150. If it removes a contradiction, it goes in |
| Eight candidates without a witness (`lost?` in the table) | Each would shift the order in its class of size | Looked for in the Mac program, US 2.2, Polish 3.0 and Chinese 3.0: none has one | Only the calculation can decide. First the constructor of `t_network_lobby`, which surely existed: the program has the destructor, and a member that only a constructor can set. Its body is a guess |
| Three inline functions of `convert_16_bit.h` that nobody calls: `alpha_1`, `alpha_2` and one with the shifted masks | Nine variables of its `.bss` lie elsewhere without them, the last ones of the program that do | With all three the unit has the original's `.bss`, and its functions stay exact ([`lost.tsv`](../../config/inlines/lost.tsv)). LINK does not see them | Put them in together with the other changes of headers: 33 units read this one, and each new name changes the state of the compiler there |
| Texts that nothing uses (`user?`): `k_text_load_network_game`, `k_text_direct_connect_game` and three more in main_menu, others in the network dialogs and combat_grid_colors | They hint at removed handlers, perhaps still in the source of Complete | No program has a user. The bodies are unknown | Read the three functions of January 2003 that use `k_text_multiplayer_message` (0x2fcd10, 0x2fd880, 0x2fd970): a body there gives a size |
| Inline or ordinary (`ordinary?`, `inline?`) | The kind decides which copy LINK keeps, one entry more or less for each | Code, order and data of the unit are the same either way. The Mac is no witness: it lacks 867 of 954 ordinary functions that Complete expanded | The calculation |
| Dropped functions whose place nothing shows | The first copy stays, so the place inside a unit counts | 510 are not in 2002. 154 have a pair on the Mac and stand right now. 97 are only reached by a pointer or a table; 259 are expanded, on the Mac too, and leave no trace | The 97: pair them by their slot in the virtual tables. The 259: no witness known |
| `can_be_stopped` and `can_be_paused` in adventure_events_playback and network_event_playback | Two functions of 16 bytes | The Mac proves `is_playing` in front of both. The two are one code there | Nothing, unless the calculation contradicts |
| The place of an inline thunk in an object is chance | Whoever takes it as given has false equations | sanctuary and dialog_kingdom_trade compiled twice with one text: two orders. `homm4 order` calls them chance | Count over several compiles which thunks change |
| Polish 3.0 and Chinese 3.0 as further equations | The same source with other compilers. The Polish one has a function at 878 places where Complete has only a copy elsewhere, and none at 1,003 of Complete's | Compared by code without addresses: 28,650 pairs, 1,509 places differ, 360 one for one, most of them members of `_Tree` | Compile our units with SP5 and its older headers for the Polish one, with the first VC6 for the Chinese one, and see whether the sizes come out |
| US 2.2: pieces that are not identified | 55 places have more unknown functions than Complete has open ones; one could be a lost function | None is in a newer unit. Read: fragments, templates of the library, `is_ocean`, `is_land`, `sum_land_transitions`, `replay_intro_clicked` | The rest, those with calls first |
| The gaps of the Mac program in the units that 2002 has, too | A Mac function without a partner can be a lost one | Only the newer units were read: none | The other 462 units; 2002 answers most |
| Members that are written and never read (`lost?` with no size) | A getter can have existed | 2002: a getter of one line is nearly always inline, so the estimate for an ordinary one is .02 to .03 | Test these last |

## Old versions

| What | Why it is worth it | Tried | Next step |
|---|---|---|---|
| 1.1 of July 2002 for the sound: `create_buffer` 0x3c9c30, `close` 0x3ca240, `stop` 0x3ca900, `play` 0x3ca6d0, `update` 0x3cae70 (offsets in the file's text) | It has the code before Complete's change, three months before the debug build | `create_buffer` and `update` are read | `fill_first_half`, `fill_second_half`, `get_volume` and the events beside the calls of 2002 |
| Texts of 1.1 against 2.2.2 and Complete | A promise that changed would be a dated error, as the ten in [the page of versions](../versions/first-release-to-complete.md) | All digits of all texts, all tables, and the texts of skills, artifacts and spells in full | The long texts of the creatures, the places on the map, the general strings. The only 1.1 is a translation: compare the meaning, not the letters |
| Quickness: did it last 2 rounds in the first release? | The page leaves out "always" there | The place in 1.0 was not found | The duration of the potion in 1.0 |
| Pairs of an old program's list can be wrong | `close_click` counted as open because 1.1 seemed to have another function; the right one, 0x6f4640, settled it | One row | For an open row that is "other" in 1.1: read the function that stands behind the neighbour there |

## Errors and games

| What | Why it is worth it | Tried | Next step |
|---|---|---|---|
| [The page of errors](../research/bugs.md): 182 of 271 entries are only read, 79 measured, 10 seen | "Read" can turn out harmless | Each was checked against the code | First the entries marked [crash] that are only read |
| [23 test maps for the errors](../tooling/error-maps.md), never opened in the game | They turn "read" into "seen" | Written with our own writer, read back by our reader | When games are played again; the guide says for each what one should see |
| Two maps that allow one minor artifact ("A A nomad_blackbow", control "A A halberd_of_speed") | They test that the game ends when it places the Nomad Blackbow (`get_artifact_model_name` 0x0042f930) | Written, not played | [`homm4-oracle test-map`](../tooling/test-map.md) makes them |
| Up to October 2002 the computer counted the harm to its own creatures as `value *= -value`; 2.2 and Complete have `-2.0` | A dated correction for [the page of versions](../versions/first-release-to-complete.md) | Read in 1.0 and 2.2, equal to 2002 when compiled so; the source has a comment (combat_ai_ranged_area_action) | One entry there |
| Smoke tests of a linked program that were never made | The program is equal in code, and still nobody saw these parts run | Two tours of about 20 stations: 13 of 13 saved games and 22 of 22 random numbers equal | Siege, combat at sea, caravan and campaign, high scores, the borders of the map, a full disk with the automatic save, hot seat; the control, one tour of the original against itself; and why small moving pictures have two states |

## Tools

None of these is part of `homm4`. Each worked for the one who wrote it.

| What it does | What it gave | What is left to do |
|---|---|---|
| Makes every form with ONE change of a function by itself, tries all of them in one debug compile, and goes on from the nearest: nested conditions, a second variable, `== true`, names for parts, locals that nobody reads, copies, assertions, another order, a statement left out | 14 functions equal to 2002 and exact, in minutes. It went through the functions whose code an old program shares | Not run: bitmap_layer, creature_traits, default_artifacts, combat_window, and the functions that Complete changed, which need a text without the change to start from. `homm4 sema forms` has the half that compiles and compares; the half that makes the forms is missing |
| The same for constructors and destructors, one compile for each form | Written, never run | `t_buy_building_window`, `t_blacksmith_window`, `t_castle_window` first; about 35 rows |
| Measures the forms for each open distance alone and compiles only the sums that fit | The constructor of `t_threat_footprint` | Written for that function alone |
| A destructor or a constructor in 2002's shape: the class without the members and bases that Complete added, in a trial header | Nine destructors explained in four lines each | `homm4 sema forms` changes one function, not a header |
| Who calls a function in an old program, and the caller's code with the names of its calls | `t_town::initialize`, the altar and `t_random_town`, where the pairing by code had found nothing | Takes the start of a function by hand |
| All paired Mac functions against ours, for calls of a folded function by the wrong name | Five calls in 7,594 pairs, all changed | Run again when `retail/mac-pairs.tsv` has grown |
