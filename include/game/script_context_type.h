// What a script belongs to and when it runs. The campaign editor offers only the actions,
// expressions and targets that make sense there.
//
// Evidence: the names of the type and of available() and is_valid() come from the debug build,
// the number of values from its bitset<16>. The names of the values are ours. They follow from
// the tables in script_target_type.cpp: which contexts have a hero, an army, a garrison,
// another army and an owner.
#ifndef SCRIPT_CONTEXT_TYPE_H
#define SCRIPT_CONTEXT_TYPE_H

enum t_script_context
{
	k_script_context_hero,
	k_script_context_hero_and_enemy,
	k_script_context_town,
	k_script_context_town_and_enemy,
	k_script_context_town_and_visitor,
	k_script_context_adv_object, // the only one with an object that can remove itself
	k_script_context_global,     // no army and no owner
	k_script_context_visitor_7,  // 7 to 9: only an army of the current player
	k_script_context_visitor_8,
	k_script_context_visitor_9,
	k_script_context_army,
	k_script_context_army_and_enemy,
	k_script_context_owned_object,
	k_script_context_garrison,
	k_script_context_garrison_and_enemy,
	k_script_context_garrison_and_visitor,

	k_script_context_count
};

#endif
