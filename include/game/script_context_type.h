// What a script belongs to and when it runs. The campaign editor offers only the actions,
// expressions and targets that make sense there.
//
// Dead in retail (never used): the game itself gives every script what it knows and asks nothing.
// Which event belongs to which value, and what the game knows in it, stands in
// docs/formats/scripts.md.
//
// Evidence: the names of the type and of available() and is_valid() come from the debug build,
// the number of values from its bitset<16>. The names of the values are ours. The campaign editor
// has the same tables, and its dialogs of the events give the numbers: 0x0073D720 for armies,
// 0x0073D7B4 for heroes, 0x007426C0 for mines and garrisons, 0x00744AD8 for towns, 0x0052E040,
// 0x0052E110 and 0x0052E270 for the three quests.
#ifndef SCRIPT_CONTEXT_TYPE_H
#define SCRIPT_CONTEXT_TYPE_H

enum t_script_context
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
