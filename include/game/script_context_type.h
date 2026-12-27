// What a script belongs to and when it runs. The campaign editor offers only the actions,
// expressions and targets that make sense there.
//
// Unused: the game itself gives every script what it knows and asks nothing.
#ifndef SCRIPT_CONTEXT_TYPE_H
#define SCRIPT_CONTEXT_TYPE_H

#include "fixed_ints.h"

enum t_script_context : i32
{
	k_script_context_hero,
	k_script_context_hero_and_enemy,
	k_script_context_town,
	k_script_context_town_and_enemy,
	k_script_context_town_and_visitor,
	k_script_context_adv_object,   // a placed event: the only one whose object can remove itself
	k_script_context_global,       // the other events of the map: no army and no owner
	k_script_context_seers_hut,    // here and in the next two: only an army of the current player
	k_script_context_quest_guard,
	k_script_context_quest_gate,
	k_script_context_army,
	k_script_context_army_and_enemy,
	k_script_context_owned_object, // dwellings, shipyards, lighthouses, windmills and the like
	k_script_context_garrison,     // also of a mine, here and in the next two
	k_script_context_garrison_and_enemy,
	k_script_context_garrison_and_visitor,

	k_script_context_count
};

#endif
