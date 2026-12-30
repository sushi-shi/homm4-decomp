// Which ways out of a combat the two sides have, and to which towns they lead.
#ifndef COMBAT_ESCAPE_DATA_H
#define COMBAT_ESCAPE_DATA_H

#include <streambuf>
#include <string>

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "adv_object_type.h"
#include "combat_side.h"

class t_adventure_map;
class t_creature_array;
class t_ownable_garrisonable_adv_object;
class t_town;

enum t_town_gate_status : i32
{
	k_town_gate_possible,
	k_town_gate_not_available,
	k_town_gate_object_prevents, // the object on the adventure map has a text of its own for it
	k_town_gate_town_blocked,
	k_town_gate_town_blocked_by_enemy,
	k_town_gate_towns_too_close,
	k_town_gate_no_town,
	k_town_gate_status_count
};

// Whether a side can retreat or surrender.
enum t_escape_status : i32
{
	k_escape_possible,
	k_escape_not_available,
	k_escape_object_prevents, // the object on the adventure map has a text of its own for it
	k_escape_from_town_or_to_neutral, // no retreat from a town, no surrender to neutral creatures
	k_escape_town_blocked,
	k_escape_town_blocked_by_enemy,
	k_escape_town_too_close,
	k_escape_no_town,
	k_escape_status_count
};

// Where the towns of each way out begin in t_combat_escape_data: first that of the attacker,
// then that of the defender.
enum
{
	k_town_for_retreat = 0,
	k_town_for_surrender = 2,
	k_town_for_gate = 4,
	k_escape_town_count = 6
};

struct t_combat_escape_data
{
	t_combat_escape_data();

	void find_towns(t_adventure_map* map, t_creature_array* const* armies, t_adv_map_point const& location, t_town const* town,
                 t_ownable_garrisonable_adv_object const* garrison);
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	// Ours, not proven: the names of the two functions.
	t_adv_map_point const& get_position(i32 index) const
	{
		return positions[index];
	}
	std::string const& get_town_name(i32 index) const
	{
		return town_names[index];
	}

	// Beside the towns, where the army goes.
	t_adv_map_point             positions[k_escape_town_count];
	t_qualified_adv_object_type object_type;  // of the place of the combat
	i32                         gold[k_combat_side_count]; // what the player has; set only if a surrender is possible
	t_escape_status             retreat_status[k_combat_side_count];
	t_escape_status             surrender_status[k_combat_side_count];
	t_town_gate_status          town_gate_status[k_combat_side_count];
	u32                town_ids[k_escape_town_count]; // the numbers that the map gives its objects
	std::string                 town_names[k_escape_town_count];
};

#endif
