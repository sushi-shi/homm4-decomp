<!-- Written by `homm4 sema dropped --write-readme`; do not edit. -->
# Functions that LINK drops

Nobody calls these functions of our source, so the executable has no code of them, and no score knows whether they are right. The
executable shows them all the same, together: LINK sorts all functions by length and number of relocations, those that it drops
too, before it [chooses among equal ones](../matching/README.md#what-the-choice-among-equal-functions-says). One function too many or
too few changes more than half of the choices, at all lengths. So the stock link gives the original's choices only when this list is
right to the last function. Until then nothing gets visibly better on the way.

| Functions of our source | |
| --- | ---: |
| in the program, or merged with an equal one there | 21,935 |
| dropped | 1,469 |
| - 2002 has them, with the same size and calls | 1,320 |
| - 2002 does not confirm them, but another program has the code of our text | 23 |
| - [2002 has them in another form](#other-in-2002) | 48 |
| - [2002 does not have them](#not-in-2002) | 78 |
| [2002 has them, and we do not](#in-2002-and-not-with-us), with a body that is not known | 11 |
| placeholders for dropped functions of GameSpy | 47 |
| placeholders for dropped functions of SmartHeap | 44 |

"The same size and calls" is the size of the unoptimized build and the places of its calls, not the code. 160/4 behind a name means
160 bytes and 4 relocations in our object, and LINK sorts by these two.

## Other in 2002

Each is a form that the developers did not write, or a change of Complete. For 42 of the 48 the change is known
("changed"): they were compiled without it and were equal, or the difference is accounted for. The others stand first in their unit.

**adventure_frame**, 6

- `create_creature_cheat(int, t_creature_array &)` 96/6: changed: the test for the expansion and the reference to the traits are Complete's (without them equal to 2002)
- `t_adventure_frame::select_first_item()` 208/9: changed: the argument of select_town is Complete's; compiled so: equal
- `t_adventure_frame::net_async_disconnected(long)` 16/1: changed: 2002 sends a message to the developers first and gives net_drop a text (push of 5 bytes), Complete 0; the words of the message are ours
- `t_adventure_frame::net_async_drop_player(unsigned long)` 112/3: changed: another network layer, not compiled. Proof: the map of 2002 has neither t_network_manager nor net_connection_lost nor net_drop_player, the three that Complete calls here, and its own function is reached from net_callback of the frame, which absent.tsv has as dropped with CommSession; of its 34 calls the first three are the message for the developers, as in its sisters of combat_window and main_menu, the others belong to t_network_session and CommMsgBuffer (GetLocalID and GetPayloadPtr are inline in the object of 2002). A trial would be about 30 stand-ins with invented content, which proves nothing
- `t_adventure_frame::net_handoff_turn(unsigned long, bool)` 64/3: changed: compiled as clear_path, clear_selection and net_send_full_update with the player and a constant: equal; 2002 has one argument and no choice between full and partial update
- `t_adventure_frame::sleep_selected_army(bool)` 448/24: changed: compared with 2002: +2 at each of the two messages is the fourth argument of ok_dialog, which 2002 does not have; compiled so: equal

**mini_map_renderer**, 5

- `mini_map_renderer_details::t_internal_map_data::add_renderer(t_mini_map_renderer *, t_counted_ptr<t_obstacle_brush_layer_map> &)` 144/2: changed: the color map is Complete's, else equal to 2002
- `t_mini_map_renderer::t_impl::~t_impl()` 288/8: changed: compiled without the color map, which is Complete's: equal, 9 calls
- `t_mini_map_renderer::t_impl::on_visibility_changed(int, int, t_vector_set<t_map_point_2d> const &)` 48/1: changed: compiled with the level as first argument of on_terrain_changed and without comparing it here: equal, 2 calls
- `mini_map_renderer_details::t_internal_map_data::t_internal_map_data(t_abstract_adventure_map const &)` 48/1: changed: compiled without the color map, which is Complete's: equal, 3 calls
- `mini_map_renderer_details::t_internal_map_data::on_terrain_changed(int, t_vector_set<t_map_point_2d> const &)` 64/1: changed: the branch's own text: there t_impl::on_terrain_changed takes the level, too, and the test of it is not here (the call stands directly behind m_impl); only the editor calls it, whose code this is

**adventure_map**, 4

- `?adventure_map::add_artifacts_to_carryover_data(t_creature const &, t_artifact_set const &, t_player const &, t_carryover_data &)` 128/2: changed: the player and the color are Complete's, 2002 adds the artifact alone; compiled so: equal
- `?adventure_map::give_artifacts(t_creature_stack &, vector<t_carryover_artifact> const &, bool, t_player_color)` 80/1: changed: 2002 has std::vector&lt;t_artifact>; by_color and the color are Complete's; compiled so: equal
- `t_adventure_map::rebuild_shroud_transitions()` 48/2: the Mac program has a pair; changed: 2002 has the text of rebuild_shroud_transitions(int team) in the loop: compiled so, size 0x155 and all 12 calls equal. Complete split it off
- `t_adventure_map::get_next_player() const` 96/1: changed: exact with both; compiled with the loop in it: equal in all 5 calls. That the loop stands one level deeper in Complete is inferred from process_day_end

**adventure_ai**, 2

- `?adventure_ai::should_neutral_army_attack(t_creature_array const &, t_creature_array const &)` 48/2: changed: 2002 multiplies by a double, which one is not known; Complete adds the value to itself; compiled with 1.5: equal, 3 calls
- `t_ai_army_builder::swap_artifacts(t_creature_array &, t_creature_array &)` 16/0: changed: equal to 2002 but for the switch, which 2002 does not have (nobody calls the function there); compiled so: equal

**blacksmith_window**, 2

- `t_blacksmith_window::add_to_total_cost(int)` 176/9: changed: 2002 enabled the button here: if (m_total_cost == 0) enable(false); else if (m_total_cost > m_gold) enable(false); else enable(true); compiled so in place of check_buy_button_disable: equal, 7 calls
- `t_blacksmith_window::subtract_from_total_cost(int)` 176/9: changed: tried 2026-12-26: changed: with if (m_total_cost == 0) enable(false); else if (m_total_cost > m_gold) enable(false); else enable(true); in place of check_buy_button_disable(), as in add_to_total_cost: equal (0x107, 7 calls)

**dialog_blacksmith**, 2

- `t_dialog_blacksmith::add_to_total_cost(int)` 320/9: changed: compiled with if (m_total_cost == 0) enable(false); else if (m_total_cost > m_gold) enable(false); else enable(true) on the button in place of check_buy_button_disable(): equal; Complete: 74 in item_clicked_up, its caller
- `t_dialog_blacksmith::subtract_from_total_cost(int)` 320/9: changed: compiled with if (m_total_cost == 0) enable(false); else if (m_total_cost > m_gold) enable(false); else enable(true) on the button in place of check_buy_button_disable(): equal; Complete: 74 in item_clicked_up, its caller

**main_menu**, 2

- `t_main_menu::net_async_connected(long)` 176/7: changed: compiled without suspend_messages and the wrong password: equal, with the message for the developers, which has a plain text without arguments; put in, the text is a guess
- `t_main_menu::net_async_disconnected(long)` 32/1: changed: compiled with the message and "else net_drop(text)": equal; the message is put in, its text is a guess

**map_renderer**, 2

- `map_renderer_details::t_internal_map_data::add_map_renderer(t_map_renderer *, t_counted_ptr<t_obstacle_brush_layer_map> &)` 160/2: changed: compiled without the obstacle brush's layers, which are Complete's: equal
- `?map_renderer::t_passability_color_maintainer::update_passability_colors()` 144/10: changed: compiled without the color of the water, which is Complete's: equal

**sound**, 2

- `?sound::t_sound_player::fill_first_half()` 224/15: changed: compiled with if (!verify_fill_first_half()) return; at the beginning and without the second question m_is_finished, which is Complete's; the test for the last position is in 2002 too: equal, 9 calls
- `?sound::t_sound_player::fill_second_half()` 240/15: changed: compiled with if (!verify_fill_second_half()) return; at the beginning and without the second question m_is_finished, which is Complete's; the test for the last position is in 2002 too: equal, 9 calls

**adv_object_model**, 1

- `t_adv_object_model_base_base::write_footprint(streambuf &) const` 384/23: tried: tried 2026-12-26: equal to 2002 with int i = 0; behind the third put, as if left over from the loops that write_bool_array has now; nothing reads it and nothing tells the name, so it is only noted (the function is not in Complete)

**adventure_events_mover**, 1

- `t_adventure_event_mover::preprocess_path(t_adventure_path const &, t_level_map_point_2d)` 624/12: the Mac program has a pair; tried: tried 2026-12-26 again, decoded first: the same answer, 3 bytes for the local and 5 + 3 for a load into EAX from a variable outside and the store; the headers of the unit declare no such int but k_tile_size, which has no sense here; untried: none

**adventure_events_set_owner**, 1

- `t_adventure_event_set_owner::t_adventure_event_set_owner(t_army *, int)` 128/7: tried: tried 2026-12-25: m_is_valid = true; in front of m_object_id makes it equal (0xca, 4 calls), as would any one bool member; not equal are an int const, an int local and m_unknown_34 = 0. Nobody calls the constructor in Complete, and neither 1.0 nor the Mac has it, so which member it was cannot be told and it is not in the source; untried: none

**ai_combat_data_cache**, 1

- `?ai_combat_data_cache::add_creatures_for_point(t_battlefield &, t_map_point_2d, int, bool, t_area_effect_point &)` 240/10: changed: is_fire is Complete's; compiled without it: equal, 11 calls

**ai_value**, 1

- `ai_value_of_tactics_increase(t_hero const *, t_skill_mastery, t_creature_array const *)` 224/7: changed: compiled without Complete's sums (2002 takes army->ai_value() into a local first, then once more times 0.01f for the speed, and has one factor more in the last line): equal; 2002 has no call of ai_bonus_for_speed here, the source has 0.01f now

**battlefield**, 1

- `t_battlefield::is_remote_controlled(t_combat_creature const &) const` 208/1: changed: Complete's own: m_lost_remote_player; compiled so: equal

**bink_wrapper**, 1

- `t_bink_wrapper::write(streambuf &) const` 144/10: ideas: tried 2026-12-26: read by the lengths, nothing compiled: the calls at 90 and 96 are c_str() and fopen(c_str(), "rb") (6 bytes apart), those at e3 and f2 fseek(file, 0, SEEK_END) and ftell(file), and file lies beyond 0x80 (15 bytes from one to the other, 12 if near), so a buffer lies on the stack. The call at c2 has 14 bytes of arguments, as a function that gets the stream and m_resource_name. Not known: the first call with 45 bytes in front of it and 52 behind, and what stands from 133 on; untried: a head with memset or a put of a version, and a loop with fread and sputn over the buffer

**bitmap_group_window**, 1

- `t_bitmap_group_window::set_bitmaps(t_cached_ptr<t_bitmap_group> const &, int)` 288/8: tried: tried 2026-12-26: equal to 2002 with 12 bytes between point = ... and m_origin = ...; four forms have them, and nothing says which it was: a copy t_screen_point position = point, read by rect + position or by nothing; point.x = rect.left and point.y = rect.top; two ints of the point. No release has the function; untried: none

**carryover_data**, 1

- `?carryover_data::read_hero_pool(streambuf &, vector<t_counted_ptr<t_hero_carryover_data>> &, int)` 512/18: the Mac program has a pair; changed: compiled without the sum in reserve, reading into a vector of its own that is swapped with the pool at the end: equal to 2002 in size and calls; Complete adds to the pool, because append() brings the data of several campaigns

**combat_creature**, 1

- `t_combat_creature::increase_permanent_death_count(int)` 32/0: changed: compiled with the test of the guardian angel that stood here up to version 2.2 (its power or count comes off again, whichever is less): equal, 0x78 bytes

**combat_model_window**, 1

- `t_combat_model_window::set(t_hero const &)` 352/12: changed: Complete: the hero in place of a town type and three bools; compiled without it: equal

**creature_array_window**, 1

- `t_creature_array_window::accept_artifact_drag(t_drag_artifact *, int)` 464/19: the Mac program has a pair; changed: compiled with a change handler without an argument: equal

**hero**, 1

- `t_hero::read_portrait_id_from_map(streambuf &)` 368/24: changed: compiled without the message about the missing addition (a local for the number, -1 when it is wrong): equal

**magic_university**, 1

- `t_magic_university::select_heroes_dialog(vector<t_hero *> const &, t_adventure_frame *, t_army *)` 224/8: changed: compiled with the constructor of the window that has no frame, as its name in 2002 says: equal, 6 calls

**new_map_dialog**, 1

- `t_new_map_item::set_visible(bool)` 112/4: changed: compiled without the window of the map type: equal

**quicksand**, 1

- `t_quicksand_spell::eliminate_extra_points()` 304/3: changed: only the places of the members, 3 bytes at each use: the shader and its map in front of them are Complete's; compiled: the 11 calls agree, left 4 differences, all multiples of 3, places in the frame

**school_of_magic**, 1

- `t_school_of_magic::select_heroes_dialog(vector<t_hero *> const &, t_adventure_frame *, t_army *)` 192/8: changed: compiled with a window as second argument of init_dialog, as its name in 2002 says: equal, 10 calls

**sorted_clip_list**, 1

- `quadnode_intersect_with_rect(t_quadtree_node &, t_screen_rect &)` 64/0: ideas: tried 2026-12-26: read by the lengths, nothing compiled: with five or more dwords of locals the prologue is 0x16, and each of the two calls has 13 bytes in front of it, as a member function of a local that gets eight bytes by value through a pointer (3 + 3 + 1 + 2 + 1 + 3), so the two may make a local from node.area and from rect; no std::max and no contains has that length. Behind them stand 98 bytes, 32 for four comparisons of locals or 54 for our four; untried: a class of its own for the two sides of a rectangle

**town**, 1

- `t_town::t_town()` 656/25: changed: tried 2026-12-26: behind init() a member without arguments, then 15 bytes and a member: a type stored in m_type (13) and a member with one small constant (5) fit: set_start_population(), m_type = k_town_life, create_building(k_building_fort): equal, and update_model(), the same, set_owner(-1): equal as well. The model is the fort of the order town, so the second is most likely the type; which functions these are cannot be told, no release has the constructor

**transition_mask**, 1

- `t_transition_mask::create(int)` 80/3: changed: tried 2026-12-26: equal to 2002 with one local of four bytes that is declared and never read (int size; as in read() below it). The function is not in Complete, and nothing but read() tells the name, so it is only noted

**windows_game**, 1

- `shut_down()` 96/9: changed: with SetWindowLong(g_main_window, GWL_EXSTYLE, 0) first and without CoUninitialize: equal to 2002, 6 calls. Complete's import table has no SetWindowLong there

## Not in 2002

New in Complete, or renamed. 66 are called in our source, as often as the list says, and the compiler expands them everywhere, so the
executable has their statements in the callers. That proves the statements, not that they were a function of their own. For 15 this was
tried on 26 December 2026: written out in the callers, 13 make the callers differ from the executable, `raise_skill` and `initialize` do
not. The names are ours where nothing else is said.

Of those without a call the comment in the source says what shows them: the campaign editor has the code of our text or calls them
(`campaign_position_choice`, `map_renderer`, `mini_map_renderer`), 2002 has the function in another class (`is_river`,
`calculate_purchase_options`), or only its use of a file stream is known (`load_carryover_file`).

**combat_window**, 9

- `?combat_window::t_normal_battlefield_creator::t_normal_battlefield_creator(t_combat_window *, t_combat_context *, t_combat_escape_data const *)` 32/1: 1 call
- `?combat_window::t_remote_battlefield_creator::t_remote_battlefield_creator(t_combat_window *, t_combat_context *, int const *, t_combat_escape_data const *, t_town_image_level, t_town_type, bool)` 96/1: 1 call
- `t_combat_window::net_action_started(t_network_message *)` 240/10: 1 call
- `t_combat_window::net_first_action_received(t_network_message *)` 16/1: 2 calls
- `t_combat_window::net_begin_move(t_network_message *)` 128/4: 1 call
- `t_combat_window::net_begin_ranged_attack(t_network_message *)` 528/29: 1 call
- `t_combat_window::net_move_to_attack(t_network_message *)` 480/29: 1 call
- `t_combat_window::net_auto_combat_off(t_network_message *)` 32/1: 1 call
- `t_combat_window::net_retreat(t_network_message *)` 32/2: the Mac program has a pair; 2 calls

**dialog_network_setup**, 7

- `t_network_setup::update_begin_button()` 144/4: 4 calls
- `t_network_setup::lock_free_panels(bool)` 96/4: 4 calls
- `t_network_setup::add_player(unsigned long)` 96/2: 1 call
- `t_network_setup::drop_player(unsigned long)` 272/9: 2 calls
- `t_network_setup::add_chat_message(string const &, string const &)` 192/11: 2 calls
- `t_network_setup::find_panel(unsigned long)` 80/1: 1 call
- `t_network_setup::receive_difficulty(t_counted_ptr<t_network_message> const &)` 96/4: 1 call

**carryover_data**, 5

- `t_carryover_artifact::t_carryover_artifact()` 32/1: 1 call
- `t_carryover_artifact::t_carryover_artifact(t_artifact const &, t_player_color)` 304/17: 4 calls
- `t_carryover_artifact::read(streambuf &)` 144/7: 1 call
- `t_carryover_artifact::write(streambuf &) const` 128/8: 1 call
- `t_carryover_data::add(t_carryover_artifact const &)` 528/12: 1 call

**chat_window**, 5

- `?chat_window::t_hidden_button::t_hidden_button(t_screen_rect, t_window *)` 112/7: 1 call
- `?chat_window::t_custom_edit_window::t_custom_edit_window(t_cached_ptr<t_font> &, t_screen_rect const &, t_window *, t_pixel_24)` 240/10: 1 call
- `?chat_window::t_custom_text_window::t_custom_text_window(t_cached_ptr<t_font> &, t_screen_rect const &, t_window *, string const &, t_pixel_24 const &, bool, bool)` 64/2: 1 call
- `t_chat_window::drag(t_screen_point)` 256/1: the Mac program has a pair; 3 calls
- `t_chat_window::update_text()` 80/1: 1 call

**adventure_frame**, 4

- `t_adventure_frame::show_local_player()` 112/4: 1 call
- `t_adventure_frame::pause_playback()` 32/0: 1 call
- `t_adventure_frame::resume_playback()` 32/0: 1 call
- `t_adventure_frame::net_hold_updates(t_network_message *)` 608/25: the Mac program has a pair; 1 call

**campaign_position_choice**, 4

- `t_campaign_position_choice::set_enabled(bool)` 16/0: no call
- `t_campaign_position_choice::set_maximum_count(unsigned char)` 16/0: no call
- `t_campaign_position_choice::set_enabled(t_player_color, bool)` 32/0: no call
- `t_campaign_position_choice::set_portrait(t_player_color, int)` 32/0: no call

**map_renderer**, 4

- `t_map_renderer::clear_obstacle_brush_layer_map(t_abstract_adventure_map const &)` 32/2: no call
- `t_map_renderer::on_multiple_adv_objects_placed(t_abstract_adventure_map const &, t_vector_set<int> const &, vector<t_vector_set<t_map_point_2d>> const &, map<int, int> const &)` 48/2: no call
- `t_map_renderer::set_obstacle_brush_layer_map(t_abstract_adventure_map const &, t_obstacle_brush_layer_map const &)` 32/2: no call
- `t_basic_isometric_map<t_isometric_tile_map_base, int>::t_basic_isometric_map<t_isometric_tile_map_base, int>(int, int, int, int const &)` 592/20: 2 calls

**caravan_memory_cache**, 3

- `t_caravan_memory_cache::t_caravan_memory_cache()` 112/5: 2 calls
- `t_caravan_memory_cache::read(streambuf &)` 352/15: 1 call
- `t_caravan_memory_cache::write(streambuf &)` 208/9: 1 call

**cloud_animation**, 3

- `t_cloud_animation::end_animation()` 64/4: 2 calls
- `?cloud_animation::t_boulder_animation::t_boulder_animation(t_battlefield &, t_combat_actor &)` 192/15: 1 call
- `?cloud_animation::t_boulder_animation::end_animation()` 64/4: 1 call

**adventure_map**, 2

- `t_adventure_map::attach_event_to_adventure_map(t_adventure_event_base *)` 240/7: 3 calls
- `t_adventure_map::get_next_player(int) const` 96/1: 1 call

**dialog_caravan_creation**, 2

- `t_dialog_caravan_creation::t_location_ptr::operator->()` 16/0: 4 calls
- `t_dialog_caravan_creation::cancel()` 64/4: 3 calls

**dialog_full_army**, 2

- `?dialog_full_army::t_dialog_full_army::t_dialog_full_army(t_window *, t_adventure_frame *, t_creature_array &, t_creature_array &)` 272/10: 1 call
- `?dialog_full_army::t_dialog_full_army::t_dialog_full_army(t_window *, t_adventure_frame *, bool, t_creature_array *, t_creature_array *)` 128/6: 1 call

**kingdom_overview_window**, 2

- `t_kingdom_overview_window::clear_army_list()` 144/1: 1 call
- `t_kingdom_overview_window::clear_town_list()` 112/1: 1 call

**mini_map_renderer**, 2

- `t_mini_map_renderer::clear_obstacle_brush_layer_map(t_abstract_adventure_map const &)` 32/2: no call
- `t_mini_map_renderer::set_obstacle_brush_layer_map(t_abstract_adventure_map const &, t_obstacle_brush_layer_map const &)` 32/2: no call

**network_combat**, 2

- `?network_combat::t_creature_array_wrapper_with_grail_data::t_creature_array_wrapper_with_grail_data(t_adventure_map *, int)` 176/10: 1 call
- `?network_combat::t_combat_context_remote::t_combat_context_remote()` 208/14: 1 call

**abstract_adventure_map**, 1

- `t_abstract_adventure_tile::is_river() const` 160/4: no call

**adv_blacksmith**, 1

- `t_adv_blacksmith_base::calculate_purchase_options(map<float, int> &, t_creature_array const &) const` 736/24: no call

**adv_dwelling**, 1

- `?adv_dwelling::get_dwelling_expansion(t_creature_type)` 32/1: 2 calls

**artifact_cost**, 1

- `?artifact_cost::t_cost_visitor::t_cost_visitor(int)` 32/1: 1 call

**combat_actor_model_cache**, 1

- `?combat_actor_model_cache::t_named_caches::t_named_caches(double)` 192/11: 1 call

**combat_results_listener**, 1

- `t_combat_results_listener::set_default_results()` 64/3: 3 calls

**cross_campaign_carryover**, 1

- `t_cross_campaign_carryover::load_carryover_file(string &)` 624/38: no call

**dialog_network_join**, 1

- `t_network_join::show_password(bool)` 272/12: 2 calls

**dialog_network_setup_player_panel**, 1

- `t_network_setup::t_player_panel::show_alignment_buttons(bool)` 160/6: 2 calls

**dialog_view_world**, 1

- `t_view_world_dialog::t_impl::close_dialog()` 32/1: 1 call

**diff**, 1

- `count_equal(t_diff_state const &)` 64/0: 1 call

**main_menu**, 1

- `t_main_menu::net_wrong_password(t_network_message *)` 272/14: 1 call

**network_application_description**, 1

- `t_network_application_description::initialize(bool)` 112/3: 2 calls

**network_manager**, 1

- `t_network_manager::disconnect()` 48/2: 2 calls

**network_peer**, 1

- `t_network_peer::close()` 48/0: 1 call

**new_map_dialog**, 1

- `t_new_map_item::get_map_type_icon(t_map_header const &) const` 288/15: 1 call

**password_challenge_listener**, 1

- `t_password_challenge_listener::is_finished()` 96/1: 2 calls

**password_entry_listener**, 1

- `t_password_entry_listener::is_finished()` 96/1: 3 calls

**run_combat**, 1

- `?run_combat::t_quick_combat_response_listener::t_quick_combat_response_listener(unsigned long)` 144/7: 1 call

**script_give_skill**, 1

- `?script_give_skill::t_skill_execution_context::raise_skill(t_skill_type, t_skill_mastery)` 144/1: 1 call

**scroll_window**, 1

- `t_clickable_text::t_clickable_text(t_cached_ptr<t_font> &, t_screen_rect const &, t_window *, string const &, t_pixel_24 const &)` 64/2: 1 call

**windows_game**, 1

- `create_mutex()` 80/7: 1 call

## In 2002, and not with us

Complete has the units of these functions, so its source probably still had them. The notes on their bodies are in [lost
bodies](../reference/lost-bodies.md) and `config/reviews/absent.tsv`.

- `t_battlefield_preset_map::calculate_passability_map(t_bitmap_layer_24 const &, t_bitmap_layer_24 const &, t_bitmap_layer_24 const &, t_screen_rect)` in battlefield_preset_map
- `?adventure_ai::is_expendable_object(t_adventure_object const *)` in adventure_ai
- `ai_value_of_abstract_artifact(t_creature_array const &, t_artifact_type)` in ai_value
- `get_physical_memory_left()` in memory_manager
- `t_creature_array_window::set_disabled(int, bool)` in creature_array_window
- `t_palette_creator::create(int, int, bool)` in palette_creator
- `t_palette_creator::get_index(t_pixel_24 const &)` in palette_creator
- `t_palette_creator::set_reserved_colors(int)` in palette_creator
- `t_color_cube::init(vector<t_counted_ptr<t_color_count>> &)` in color_cube
- `t_color_cube::verify()` in color_cube
- `t_color_cube::cut(t_color_cube &)` in color_cube
