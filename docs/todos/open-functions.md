# Open functions

Functions whose code is not yet the original's. `homm4 status update` writes the first two columns from the banked scores and
leaves the others as they are; `homm4 status functions --non-exact` gives the scores. What was tried stands beside each function
in the source, in the paragraph `Evidence:`.

"Decision" is the answer of `homm4 vc6 states` ([what it means](../vc6/state-oracle.md)): `one` if one decision of the
compiler brings the original, `source` if none does.

| Function | Unit | Decision | What is left |
| --- | --- | --- | --- |
| `0x0047b720` `t_adventure_ai::do_turn` | `adventure_ai` | | not examined |
| `0x004a48d0` `t_adventure_frame::~t_adventure_frame` | `adventure_frame` | one | one register: ECX for the address of a member, ours takes EAX |
| `0x004aa200` `t_adventure_frame::create_buttons` | `adventure_frame` | source | the turn of the registers from line 9 on, and two places in the frame |
| `0x004bd620` `t_adventure_frame::menu_click` | `adventure_frame` | source | the original costs 1 to 6 tuples more and joins the ends of the last two arms |
| `0x004c4a50` `t_adventure_frame::evaluate_victory_condition` | `adventure_frame` | source | one place in the frame |
| `0x004daff0` `t_adventure_map::calculate_ferry_groups` | `adventure_map` | | not examined |
| `0x00500160` `t_adventure_path_finder::get_path` | `adventure_path_finder` | source | registers: the original keeps the column of the previous point in EBP through the loop |
| `0x00562620` `t_battlefield::place_castle` | `battlefield` | source | one distinct expression less in front of `items[i]`; 2002 sets a local to 0 before the test for the gate |
| `0x00563580` `t_battlefield::initialize_cell_vertex_map` | `battlefield` | | not examined |
| `0x00572370` `t_battlefield::get_impeded_angles` | `battlefield` | source | registers from line 53 on |
| `0x00577ba0` `t_battlefield::open_gate` | `battlefield` | one | `mark_gate` stays a call in the original, ours is copied |
| `0x00577c30` `t_battlefield::check_gate_close` | `battlefield` | one | the same call |
| `0x005e7ad0` `t_combat_area_shader::set_area` | `combat_area_shader` | source | one exchange of registers behind the array of the data |
| `0x005f4660` `t_combat_creature::append_handler` | `combat_creature` | source | a destructor that nothing reaches at the end, as if the function had a second exit |
| `0x0062b470` `t_combat_window::t_combat_window` | `combat_window` | | not examined |
| `0x0062df10` `place_army` | `combat_window` | source | the constant 0 needs its register before `army[i]`; 2002 has one local with an empty constructor more |
| `0x006681e0` `t_default_hero_list::get_unused` | `default_heroes` | one | base and index of one address change places |
| `0x0068d570` `t_dialog_caravan_creation::on_towns_changed` | `dialog_caravan_creation` | | our loop keeps a second pointer for the target of `erase` |
| `0x0068f1f0` `t_dialog_caravan_creation::update_text_and_creators` | `dialog_caravan_creation` | one | the original costs 17 to 57 tuples more |
| `0x006e48e0` `t_network_setup::process_message` | `dialog_network_setup` | source | three places in the frame |
| `0x00702520` `t_compare_depth, int *)` | `dialog_view_world` | | not examined |
| `0x00707a90` `draw_adventure_tile_4_bit_mask` | `draw_adventure_tile` | source | in the right half the mask and the light have each other's register |
| `0x00737750` `get_class_name` | `hero_class_properties` | one | base and index of one address change places |
| `0x00737af0` `get_class_description` | `hero_class_properties` | one | the same |
| `0x007a90f0` `t_network_manager::get_local_ip_address` | `network_manager` | | not examined |
| `0x007e4290` `t_player::set_to_computer` | `player` | | not examined |
| `0x00840770` `t_seminary_window::buy_clicked` | `seminary_window` | source | the empty title has another place in the frame; one call of 2002 is not known |
| `0x0089bf40` `t_town::read` | `town` | one | the original costs 27 to 46 tuples more |

## How a row is closed

The row goes away with the next banked scores once the function is exact. A function that fell because something proven came into
its text gets a row again: the proven part stays, and what else is missing has to be found. Do not close a row with a form that
is there only for the bytes.
