#include "precompiled.h"

#include "adv_shipyard.h"

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_path_finder.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "footprint.h"
#include "map_rect_2d.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"

namespace
{
	DATA_AT(0x00a97ea4)
	t_object_registration<t_adv_shipyard> g_shipyard_registration(k_adv_object_shipyard);

	int const k_map_version = 2;
	int const k_ship_distance = 2; // how far from the shipyard the ship can be

	inline int to_base_class_map_format_version(int version)
	{
		return version;
	}
}

bool t_adv_shipyard::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	return t_owned_scriptable_adv_object::read_from_map(stream, handler, to_base_class_map_format_version(version));
}

// Builds a ship for the current player for 1000 gold and 10 wood. The player is asked first;
// if no place at the shipyard is free or the funds are too small, the dialog only says so. The
// computer gets no dialog and builds whenever it can pay and a place is free.
VA(0x00469ca0, 0x701)
void t_adv_shipyard::build_ship(t_town_type type)
{
	t_player&        player = get_map()->get_current_player();
	t_adv_map_point  position;
	t_material_array cost;

	cost[k_gold] = k_ship_gold_cost;
	cost[k_wood] = k_ship_wood_cost;
	if (player.is_computer())
	{
		if (player.get_funds() < cost || !find_new_ship_position(position))
			return;
	}
	else
	{
		std::string                   text;
		t_counted_ptr<t_basic_dialog> dialog;
		bool                          can_build = false;

		dialog = new t_basic_dialog(NULL);
		if (!find_new_ship_position(position))
			text = get_text("full");
		else
		{
			dialog->add_materials(cost, true);
			if (player.get_funds() < cost)
				text = get_text("denied");
			else
			{
				text = get_text("initial");
				dialog->add_cancel_button();
				dialog->set_default_result(t_basic_dialog::k_result_cancel);
				can_build = true;
			}
			text = replace_keywords(text, cost);
		}

		t_adv_map_point trigger;

		get_trigger_cell(trigger);
		dialog->add_ok_button();
		dialog->set_text(text);
		dialog->open(get_dialog_bottom(trigger));

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_shipyard)->play(get_sound_volume());
		if (!dialog->run_modal())
		{
			play_music(music);
			return;
		}
		play_music(music);
		if (!can_build)
			return;
	}

	t_army*            ship = new t_army(type);
	t_adventure_frame* frame = get_adventure_frame();

	ship->set_owner(get_map()->get_current_player_number());
	ship->place(*get_map(), position);
	player.spend(cost);
	frame->reset_pathfinder();
	frame->update();
}

VA(0x0046a3b0, 0x24e)
void t_adv_shipyard::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                      t_adventure_frame* frame)
{
	if (!same_team(army->get_owner(), get_owner()))
	{
		if (army->get_living_hero_count() == 0)
		{
			if (army->is_local_human())
				ok_dialog(get_text("no_heroes"));
			return;
		}
		set_owner(army->get_owner_number());
	}

	t_player* player = army->get_owner();

	if (player == NULL)
		return;
	build_ship(army->get_creatures().get_leader().get_alignment());
}

VA(0x0046a600, 0x165)
void t_adv_shipyard::left_double_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	if (!frame->can_act())
	{
		ok_dialog(frame->get_cannot_act_text());
		return;
	}

	t_adventure_map* map = get_map();

	if (map->get_current_player_number() != map->get_local_player_number())
		return;
	if (!same_team(&map->get_current_player(), get_owner()))
		return;
	build_ship(map->get_current_player().get_alignment());
}

static bool find_new_ship_position(t_adventure_map const* map, t_adv_map_point& result, t_map_rect_2d const& rect)
{
	for (result.row = rect.top(); result.row < rect.bottom(); result.row++)
	{
		for (result.column = rect.left(); result.column < rect.right(); result.column++)
		{
			if (map->can_place_new_boat(result, false))
				return true;
		}
	}
	return false;
}

// Looks for a free place in a border of k_ship_distance cells round the shipyard: four parts, one
// after the other, and each of them row by row.
//
//             columns
//      rows   +--------------+-----+
//             |      4       |     |
//             +-----+--------+     |
//             |  3  |shipyard|  2  |
//             +-----+--------+-----+
//             |          1         |
//             +--------------------+
//
// On the screen 1 lies to the lower left and 2 to the lower right.
VA(0x0046a770, 0x1e8)
bool t_adv_shipyard::find_new_ship_position(t_adv_map_point& result) const
{
	t_map_rect_2d   rect;
	t_adv_map_point position = get_position();
	t_map_point_2d  size = get_footprint().get_size();

	result.level = get_position().level;
	result.on_bridge = false;
	rect.top_left.row = position.row + size.row;
	rect.top_left.column = position.column - k_ship_distance;
	rect.bottom_right.row = rect.top_left.row + k_ship_distance;
	rect.bottom_right.column = position.column + size.column + k_ship_distance;
	if (::find_new_ship_position(m_map, result, rect))
		return true;
	rect.top_left.row = position.row - k_ship_distance;
	rect.top_left.column = position.column + size.column;
	rect.bottom_right.row = position.row + size.row;
	rect.bottom_right.column = rect.top_left.column + k_ship_distance;
	if (::find_new_ship_position(m_map, result, rect))
		return true;
	rect.top_left.row = position.row;
	rect.top_left.column = position.column - k_ship_distance;
	rect.bottom_right.row = position.row + size.row;
	rect.bottom_right.column = position.column;
	if (::find_new_ship_position(m_map, result, rect))
		return true;
	rect.top_left.row = position.row - k_ship_distance;
	rect.top_left.column = position.column - k_ship_distance;
	rect.bottom_right.row = position.row;
	rect.bottom_right.column = position.column + size.column;
	if (::find_new_ship_position(m_map, result, rect))
		return true;
	return false;
}

VA(0x0046a960, 0xd)
void t_adv_shipyard::read_postplacement(t_adventure_map& map)
{
	map.add_shipyard(*this);
	t_owned_scriptable_adv_object::read_postplacement(map);
}

VA(0x0046a970, 0x28)
bool t_adv_shipyard::preplacement(t_adventure_map& map, int pass)
{
	if (pass == k_first_preplacement_pass)
		map.add_shipyard(*this);
	return t_owned_scriptable_adv_object::preplacement(map, pass);
}

VA(0x0046a9a0, 0x25)
void t_adv_shipyard::on_removed()
{
	get_map()->remove_shipyard(*this);
	t_owned_scriptable_adv_object::on_removed();
}

static void add_pathing_destinations(t_adventure_map const* map, int level, t_adventure_path_point const& point,
                                     t_adventure_path_finder& finder, t_map_rect_2d const& rect)
{
	t_adv_map_point position;

	position.on_bridge = false;
	position.level = level;
	for (position.row = rect.top(); position.row < rect.bottom(); position.row++)
	{
		for (position.column = rect.left(); position.column < rect.right(); position.column++)
		{
			if (map->can_place_new_boat(position, false))
				finder.push(position, point, point.movement_left, 0, 0, k_army_path_at_sea);
		}
	}
}

VA(0x0046a9d0, 0x3ca)
void t_adv_shipyard::pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const
{
	t_path_search_type type = finder.get_path_type();

	if (type == k_path_search_destinations)
	{
		if (!same_team(get_owner(), finder.get_army()->get_owner()))
		{
			t_creature_array const* army = finder.get_army();

			if (army->get_living_hero_count() == 0)
				return;

			t_adventure_tile& tile = get_map()->get_adv_tile(point); // Dead in retail (never read): only get_map() is called
			t_adv_map_point   position;

			if (find_new_ship_position(position))
				finder.push(position, point, point.movement_left, 0, get_ai()->get_ship_construction_barrier(), k_army_path_at_sea);
		}
	}
	else if (type == k_path_search_caravan)
	{
		if (point.state != k_army_path_on_land)
			return;

		t_creature_array* army = finder.get_army();

		if (!same_team(army->get_owner(), get_owner()))
			return;

		t_map_rect_2d        rect;
		t_level_map_point_2d position = get_position();
		t_map_point_2d       size = get_footprint().get_size();

		rect.top_left.row = position.row + size.row;
		rect.top_left.column = position.column - k_ship_distance;
		rect.bottom_right.row = rect.top_left.row + k_ship_distance;
		rect.bottom_right.column = position.column + size.column + k_ship_distance;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
		rect.top_left.row = position.row - k_ship_distance;
		rect.top_left.column = position.column + size.column;
		rect.bottom_right.row = position.row + size.row;
		rect.bottom_right.column = rect.top_left.column + k_ship_distance;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
		rect.top_left.row = position.row;
		rect.top_left.column = position.column - k_ship_distance;
		rect.bottom_right.row = position.row + size.row;
		rect.bottom_right.column = position.column;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
		rect.top_left.row = position.row - k_ship_distance;
		rect.top_left.column = position.column - k_ship_distance;
		rect.bottom_right.row = position.row;
		rect.bottom_right.column = position.column + size.column;
		add_pathing_destinations(m_map, position.level, point, finder, rect);
	}
}
