#include "precompiled.h"

#include "combat_escape_data.h"

#include "adventure_object_global_id.h"
#include "combat_side.h"
#include "creature_array.h"
#include "ownable_garrisonable_adv_object.h"
#include "player.h"
#include "streambuf_operators.h"
#include "town.h"

DATA_AT(0x0098ec90)
static unsigned short const k_version = 0;

// In cells of the adventure map, also for the town gate.
static int const k_minimum_town_distance = 10;

VA(0x007e66d0, 0x64)
t_combat_escape_data::t_combat_escape_data()
{
	for (int i = 0; i < k_combat_side_count; i++)
	{
		retreat_status[i] = k_escape_status_count;
		surrender_status[i] = k_escape_status_count;
		town_gate_status[i] = k_town_gate_status_count;
	}
}

// Finds out, before a combat, how each side could leave it. All three ways lead to the nearest
// town of the player or of an ally that is far enough away and has room for the army beside it.
// Where there is none, the status keeps the reason, and the combat shows it when the player asks.
// `town` is that of the defender, `garrison` the object on the map whose creatures defend it. A
// defender cannot retreat from a town, but may surrender or cast Town Gate there.
VA(0x007e6740, 0x6c3)
void t_combat_escape_data::find_towns(t_adventure_map* map, t_creature_array* const* armies, t_adv_map_point const& location,
                                      t_town const* town, t_ownable_garrisonable_adv_object const* garrison)
{
	for (int i = 0; i < k_combat_side_count; i++)
	{
		retreat_status[i] = k_escape_status_count;
		surrender_status[i] = k_escape_status_count;
		town_gate_status[i] = k_town_gate_status_count;
		if (i != k_combat_side_attacker)
		{
			if (garrison != NULL && !garrison->can_remove_garrison())
			{
				retreat_status[i] = k_escape_object_prevents;
				surrender_status[i] = k_escape_object_prevents;
				town_gate_status[i] = k_town_gate_object_prevents;
				object_type = garrison->get_type();
				continue;
			}
			if (town != NULL)
				retreat_status[i] = k_escape_from_town_or_to_neutral;
		}

		t_player* player = armies[i]->get_owner();

		if (player == NULL)
		{
			if (retreat_status[i] == k_escape_status_count)
				retreat_status[i] = k_escape_not_available;
			if (surrender_status[i] == k_escape_status_count)
				surrender_status[i] = k_escape_not_available;
			if (town_gate_status[i] == k_town_gate_status_count)
				town_gate_status[i] = k_town_gate_not_available;
			continue;
		}
		if (surrender_status[i] == k_escape_status_count && armies[!i]->get_owner() == NULL)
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

		if (nearest_town != NULL)
		{
			if (retreat_status[i] == k_escape_status_count)
			{
				retreat_status[i] = k_escape_possible;
				town_names[i + k_town_for_retreat] = nearest_town->get_name();
				town_ids[i + k_town_for_retreat] = nearest_town->get_global_id();
				positions[i + k_town_for_retreat] = destination;
			}
			if (surrender_status[i] == k_escape_status_count)
			{
				surrender_status[i] = k_escape_possible;
				town_names[i + k_town_for_surrender] = nearest_town->get_name();
				town_ids[i + k_town_for_surrender] = nearest_town->get_global_id();
				positions[i + k_town_for_surrender] = destination;
				gold[i] = player->get_funds()[k_gold];
			}
			if (town_gate_status[i] == k_town_gate_status_count)
			{
				town_gate_status[i] = k_town_gate_possible;
				town_names[i + k_town_for_gate] = nearest_town->get_name();
				town_ids[i + k_town_for_gate] = nearest_town->get_global_id();
				positions[i + k_town_for_gate] = destination;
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
	for (int i = 0; i < k_combat_side_count; i++)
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
			if (!read_string16(stream, town_names[i + k_town_for_retreat]))
				return false;
			positions[i + k_town_for_retreat].row = get<int>(stream);
			positions[i + k_town_for_retreat].column = get<int>(stream);
			positions[i + k_town_for_retreat].level = get<unsigned char>(stream);
			positions[i + k_town_for_retreat].on_bridge = get<bool>(stream);
			town_ids[i + k_town_for_retreat] = read_adventure_global_id(stream);
		}
		if (surrender_status[i] == k_escape_possible)
		{
			if (!read_string16(stream, town_names[i + k_town_for_surrender]))
				return false;
			positions[i + k_town_for_surrender].row = get<int>(stream);
			positions[i + k_town_for_surrender].column = get<int>(stream);
			positions[i + k_town_for_surrender].level = get<unsigned char>(stream);
			positions[i + k_town_for_surrender].on_bridge = get<bool>(stream);
			town_ids[i + k_town_for_surrender] = read_adventure_global_id(stream);
			gold[i] = get<int>(stream);
		}
		if (town_gate_status[i] == k_town_gate_possible)
		{
			if (!read_string16(stream, town_names[i + k_town_for_gate]))
				return false;
			positions[i + k_town_for_gate].row = get<int>(stream);
			positions[i + k_town_for_gate].column = get<int>(stream);
			positions[i + k_town_for_gate].level = get<unsigned char>(stream);
			positions[i + k_town_for_gate].on_bridge = get<bool>(stream);
			town_ids[i + k_town_for_gate] = read_adventure_global_id(stream);
		}
	}
	if (retreat_status[k_combat_side_defender] == k_escape_object_prevents
	    || surrender_status[k_combat_side_defender] == k_escape_object_prevents
	    || town_gate_status[k_combat_side_defender] == k_town_gate_object_prevents)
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
	for (int i = 0; i < k_combat_side_count; i++)
	{
		put<unsigned short>(stream, retreat_status[i]);
		put<unsigned short>(stream, surrender_status[i]);
		put<unsigned short>(stream, town_gate_status[i]);
		if (retreat_status[i] == k_escape_possible)
		{
			if (!write_string16(stream, town_names[i + k_town_for_retreat]))
				return false;
			put(stream, positions[i + k_town_for_retreat].row);
			put(stream, positions[i + k_town_for_retreat].column);
			put<unsigned char>(stream, positions[i + k_town_for_retreat].level);
			put(stream, positions[i + k_town_for_retreat].on_bridge);
			write_adventure_global_id(stream, town_ids[i + k_town_for_retreat]);
		}
		if (surrender_status[i] == k_escape_possible)
		{
			if (!write_string16(stream, town_names[i + k_town_for_surrender]))
				return false;
			put(stream, positions[i + k_town_for_surrender].row);
			put(stream, positions[i + k_town_for_surrender].column);
			put<unsigned char>(stream, positions[i + k_town_for_surrender].level);
			put(stream, positions[i + k_town_for_surrender].on_bridge);
			write_adventure_global_id(stream, town_ids[i + k_town_for_surrender]);
			put(stream, gold[i]);
		}
		if (town_gate_status[i] == k_town_gate_possible)
		{
			if (!write_string16(stream, town_names[i + k_town_for_gate]))
				return false;
			put(stream, positions[i + k_town_for_gate].row);
			put(stream, positions[i + k_town_for_gate].column);
			put<unsigned char>(stream, positions[i + k_town_for_gate].level);
			put(stream, positions[i + k_town_for_gate].on_bridge);
			write_adventure_global_id(stream, town_ids[i + k_town_for_gate]);
		}
	}
	if (retreat_status[k_combat_side_defender] == k_escape_object_prevents
	    || surrender_status[k_combat_side_defender] == k_escape_object_prevents
	    || town_gate_status[k_combat_side_defender] == k_town_gate_object_prevents)
	{
		if (!::write(stream, object_type))
			return false;
	}
	return true;
}
