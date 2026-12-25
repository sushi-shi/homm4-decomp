#include "precompiled.h"

#include "combat_escape_data.h"

#include "adventure_object_global_id.h"
#include "creature_array.h"
#include "ownable_garrisonable_adv_object.h"
#include "player.h"
#include "streambuf_adv_map_point.h"
#include "streambuf_operators.h"
#include "town.h"
#include "va.h"

DATA(0x0098ec90)
static unsigned short const k_version = 0;

static int const k_minimum_town_distance = 10;

VA(0x007e66d0, 0x64)
t_combat_escape_data::t_combat_escape_data()
{
	for (int i = 0; i < 2; i++)
	{
		retreat_status[i] = k_escape_status_count;
		surrender_status[i] = k_escape_status_count;
		town_gate_status[i] = k_town_gate_status_count;
	}
}

VA(0x007e6740, 0x6c3)
void t_combat_escape_data::find_towns(t_adventure_map* map, t_creature_array* const* armies, t_adv_map_point const& location,
                                      t_town const* town, t_ownable_garrisonable_adv_object const* garrison)
{
	for (int i = 0; i < 2; i++)
	{
		retreat_status[i] = k_escape_status_count;
		surrender_status[i] = k_escape_status_count;
		town_gate_status[i] = k_town_gate_status_count;
		if (i != 0)
		{
			if (garrison != 0 && !garrison->can_remove_garrison())
			{
				retreat_status[i] = k_escape_object_prevents;
				surrender_status[i] = k_escape_object_prevents;
				town_gate_status[i] = k_town_gate_object_prevents;
				object_type = garrison->get_type();
				continue;
			}
			if (town != 0)
				retreat_status[i] = k_escape_from_town_or_to_neutral;
		}

		t_player* player = armies[i]->get_owner();

		if (player == 0)
		{
			if (retreat_status[i] == k_escape_status_count)
				retreat_status[i] = k_escape_not_available;
			if (surrender_status[i] == k_escape_status_count)
				surrender_status[i] = k_escape_not_available;
			if (town_gate_status[i] == k_town_gate_status_count)
				town_gate_status[i] = k_town_gate_not_available;
			continue;
		}
		if (surrender_status[i] == k_escape_status_count && armies[i == 0]->get_owner() == 0)
			surrender_status[i] = k_escape_from_town_or_to_neutral;

		t_adv_map_point destination;

		if (retreat_status[i] != k_escape_status_count && surrender_status[i] != k_escape_status_count
		    && town_gate_status[i] != k_town_gate_status_count)
			continue;

		bool    enemy_near = false;
		bool    no_space = false;
		bool    too_near = false;
		t_town* nearest_town = find_nearest_town(map, player, location, destination, armies[i], town, &enemy_near, &no_space,
		                                         true, k_minimum_town_distance, &too_near);

		if (nearest_town != 0)
		{
			if (retreat_status[i] == k_escape_status_count)
			{
				retreat_status[i] = k_escape_possible;
				town_names[i] = nearest_town->get_name();
				town_ids[i] = nearest_town->get_global_id();
				positions[i] = destination;
			}
			if (surrender_status[i] == k_escape_status_count)
			{
				surrender_status[i] = k_escape_possible;
				town_names[i + 2] = nearest_town->get_name();
				town_ids[i + 2] = nearest_town->get_global_id();
				positions[i + 2] = destination;
				gold[i] = player->get_funds()[k_gold];
			}
			if (town_gate_status[i] == k_town_gate_status_count)
			{
				town_gate_status[i] = k_town_gate_possible;
				town_names[i + 4] = nearest_town->get_name();
				town_ids[i + 4] = nearest_town->get_global_id();
				positions[i + 4] = destination;
			}
		}
		else if (enemy_near)
		{
			if (retreat_status[i] == k_escape_status_count)
				retreat_status[i] = k_escape_town_blocked_by_enemy;
			if (surrender_status[i] == k_escape_status_count)
				surrender_status[i] = k_escape_town_blocked_by_enemy;
			if (town_gate_status[i] == k_town_gate_status_count)
				town_gate_status[i] = k_town_gate_town_blocked_by_enemy;
		}
		else if (no_space)
		{
			if (retreat_status[i] == k_escape_status_count)
				retreat_status[i] = k_escape_town_blocked;
			if (surrender_status[i] == k_escape_status_count)
				surrender_status[i] = k_escape_town_blocked;
			if (town_gate_status[i] == k_town_gate_status_count)
				town_gate_status[i] = k_town_gate_town_blocked;
		}
		else if (too_near)
		{
			if (retreat_status[i] == k_escape_status_count)
				retreat_status[i] = k_escape_town_too_close;
			if (surrender_status[i] == k_escape_status_count)
				surrender_status[i] = k_escape_town_too_close;
			if (town_gate_status[i] == k_town_gate_status_count)
				town_gate_status[i] = k_town_gate_towns_too_close;
		}
		else
		{
			if (retreat_status[i] == k_escape_status_count)
				retreat_status[i] = k_escape_no_town;
			if (surrender_status[i] == k_escape_status_count)
				surrender_status[i] = k_escape_no_town;
			if (town_gate_status[i] == k_town_gate_status_count)
				town_gate_status[i] = k_town_gate_no_town;
		}
	}
}

VA(0x007e6e10, 0x4f8)
bool t_combat_escape_data::read(std::streambuf& stream)
{
	if (get<unsigned short>(stream) > k_version)
		return false;
	for (int i = 0; i < 2; i++)
	{
		retreat_status[i] = t_escape_status(get<unsigned short>(stream));
		surrender_status[i] = t_escape_status(get<unsigned short>(stream));
		town_gate_status[i] = t_town_gate_status(get<unsigned short>(stream));
		if (retreat_status[i] < 0 || retreat_status[i] >= k_escape_status_count)
			return false;
		if (surrender_status[i] < 0 || surrender_status[i] >= k_escape_status_count)
			return false;
		if (town_gate_status[i] < 0 || town_gate_status[i] >= k_town_gate_status_count)
			return false;
		if (retreat_status[i] == k_escape_possible)
		{
			if (!read_string16(stream, town_names[i]))
				return false;
			positions[i].row = get<int>(stream);
			positions[i].column = get<int>(stream);
			positions[i].level = get<unsigned char>(stream);
			positions[i].on_bridge = get<bool>(stream);
			town_ids[i] = read_adventure_global_id(stream);
		}
		if (surrender_status[i] == k_escape_possible)
		{
			if (!read_string16(stream, town_names[i + 2]))
				return false;
			positions[i + 2].row = get<int>(stream);
			positions[i + 2].column = get<int>(stream);
			positions[i + 2].level = get<unsigned char>(stream);
			positions[i + 2].on_bridge = get<bool>(stream);
			town_ids[i + 2] = read_adventure_global_id(stream);
			gold[i] = get<int>(stream);
		}
		if (town_gate_status[i] == k_town_gate_possible)
		{
			if (!read_string16(stream, town_names[i + 4]))
				return false;
			positions[i + 4].row = get<int>(stream);
			positions[i + 4].column = get<int>(stream);
			positions[i + 4].level = get<unsigned char>(stream);
			positions[i + 4].on_bridge = get<bool>(stream);
			town_ids[i + 4] = read_adventure_global_id(stream);
		}
	}
	if (retreat_status[1] == k_escape_object_prevents || surrender_status[1] == k_escape_object_prevents
	    || town_gate_status[1] == k_town_gate_object_prevents)
	{
		if (!::read(stream, object_type))
			return false;
	}
	return true;
}

VA(0x007e7310, 0x4ef)
bool t_combat_escape_data::write(std::streambuf& stream) const
{
	put(stream, k_version);
	for (int i = 0; i < 2; i++)
	{
		put<unsigned short>(stream, retreat_status[i]);
		put<unsigned short>(stream, surrender_status[i]);
		put<unsigned short>(stream, town_gate_status[i]);
		if (retreat_status[i] == k_escape_possible)
		{
			if (!write_string16(stream, town_names[i]))
				return false;
			put(stream, positions[i].row);
			put(stream, positions[i].column);
			put<unsigned char>(stream, positions[i].level);
			put(stream, positions[i].on_bridge);
			write_adventure_global_id(stream, town_ids[i]);
		}
		if (surrender_status[i] == k_escape_possible)
		{
			if (!write_string16(stream, town_names[i + 2]))
				return false;
			put(stream, positions[i + 2].row);
			put(stream, positions[i + 2].column);
			put<unsigned char>(stream, positions[i + 2].level);
			put(stream, positions[i + 2].on_bridge);
			write_adventure_global_id(stream, town_ids[i + 2]);
			put(stream, gold[i]);
		}
		if (town_gate_status[i] == k_town_gate_possible)
		{
			if (!write_string16(stream, town_names[i + 4]))
				return false;
			put(stream, positions[i + 4].row);
			put(stream, positions[i + 4].column);
			put<unsigned char>(stream, positions[i + 4].level);
			put(stream, positions[i + 4].on_bridge);
			write_adventure_global_id(stream, town_ids[i + 4]);
		}
	}
	if (retreat_status[1] == k_escape_object_prevents || surrender_status[1] == k_escape_object_prevents
	    || town_gate_status[1] == k_town_gate_object_prevents)
	{
		if (!::write(stream, object_type))
			return false;
	}
	return true;
}
