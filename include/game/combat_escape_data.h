// Which ways out of a combat the two sides have, and to which towns they lead.
//
// Evidence: no name is known; homm4-symbols calls the class t_combat_town_info.
// t_battlefield holds a pointer to it at 0x470, can_retreat (0x0057a5b0), can_surrender
// (0x0057b1f0) and the town gate (0x0061e6a0) read it. The constructor 0x007e66d0 and the
// assignment in t_saved_combat (0x0080d540) give the layout.
#ifndef COMBAT_ESCAPE_DATA_H
#define COMBAT_ESCAPE_DATA_H

#include <streambuf>
#include <string>

#include "adv_map_point.h"
#include "adv_object_type.h"

class t_adventure_map;
class t_creature_array;
class t_ownable_garrisonable_adv_object;
class t_town;

enum t_town_gate_status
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
//
// Evidence: the names are ours.
enum t_escape_status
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

	// Chosen for the match, not proven: the names of the two functions. That the game asks for the
	// point and for the name through an inline function where a combat is over is shown by its
	// calls: post_process_apply_combat_surrender() and post_process_combat_results() have six small
	// copies more there than with the members read directly.
	t_adv_map_point const& get_position(int index) const
	{
		return positions[index];
	}
	std::string const& get_town_name(int index) const
	{
		return town_names[index];
	}

	// Beside the towns, where the army goes.
	t_adv_map_point             positions[k_escape_town_count];
	t_qualified_adv_object_type object_type;  // of the place of the combat
	int                         gold[2]; // what the player has; set only if a surrender is possible
	t_escape_status             retreat_status[2];
	t_escape_status             surrender_status[2];
	t_town_gate_status          town_gate_status[2]; // for the attacker and the defender
	unsigned int                town_ids[k_escape_town_count]; // the numbers that the map gives its objects
	std::string                 town_names[k_escape_town_count];
}; // SIZE(t_combat_escape_data, 0x104)

#endif
