// Which targets the campaign editor offers to a script.
//
// Evidence: the game still has the four tables at 0x00993118. The one of the armies has a column
// more than there are targets.
#include "precompiled.h"

#include "script_target_type.h"

// Dead in retail (never called).
bool is_valid(t_script_context context, t_script_stack_target target)
{
	static bool const k_valid[k_script_context_count][k_script_stack_target_count] =
	{
		{ true, true, false, false }, // hero
		{ true, true, false, true }, // hero and enemy
		{ false, false, true, false }, // town
		{ false, false, true, true }, // town and enemy
		{ false, true, true, false }, // town and visitor
		{ false, true, false, false }, // adv object
		{ false, false, false, false }, // global
		{ false, true, false, false }, // seer's hut
		{ false, true, false, false }, // quest guard
		{ false, true, false, false }, // quest gate
		{ false, true, false, false }, // army
		{ false, true, false, true }, // army and enemy
		{ false, false, false, false }, // owned object
		{ false, false, true, false }, // garrison
		{ false, false, true, true }, // garrison and enemy
		{ false, true, true, false }, // garrison and visitor
	};

	assert(context >= 0 && context < k_script_context_count);
	assert(target >= 0 && target < k_script_stack_target_count);
	return k_valid[context][target];
}

// Dead in retail (never called).
bool is_valid(t_script_context context, t_script_hero_target target)
{
	static bool const k_valid[k_script_context_count][k_script_hero_target_count] =
	{
		{ true, true, false, false, true, false, false, true, false, false }, // hero
		{ true, true, false, true, true, false, true, true, false, true }, // hero and enemy
		{ false, false, true, false, false, true, false, false, true, false }, // town
		{ false, false, true, true, false, true, true, false, true, true }, // town and enemy
		{ false, true, true, false, true, true, false, true, true, false }, // town and visitor
		{ false, true, false, false, true, false, false, true, false, false }, // adv object
		{ false, false, false, false, false, false, false, false, false, false }, // global
		{ false, true, false, false, true, false, false, true, false, false }, // seer's hut
		{ false, true, false, false, true, false, false, true, false, false }, // quest guard
		{ false, true, false, false, true, false, false, true, false, false }, // quest gate
		{ false, true, false, false, true, false, false, true, false, false }, // army
		{ false, true, false, true, true, false, true, true, false, true }, // army and enemy
		{ false, false, false, false, false, false, false, false, false, false }, // owned object
		{ false, false, true, false, false, true, false, false, true, false }, // garrison
		{ false, false, true, true, false, true, true, false, true, true }, // garrison and enemy
		{ false, true, true, false, true, true, false, true, true, false }, // garrison and visitor
	};

	assert(context >= 0 && context < k_script_context_count);
	assert(target >= 0 && target < k_script_hero_target_count);
	return k_valid[context][target];
}

// Dead in retail (never called).
bool is_valid(t_script_context context, t_script_army_target target)
{
	static bool const k_valid[k_script_context_count][k_script_stack_target_count] =
	{
		{ true, false, false }, // hero
		{ true, false, true }, // hero and enemy
		{ false, true, false }, // town
		{ false, true, true }, // town and enemy
		{ true, true, false }, // town and visitor
		{ true, false, false }, // adv object
		{ false, false, false }, // global
		{ true, false, false }, // seer's hut
		{ true, false, false }, // quest guard
		{ true, false, false }, // quest gate
		{ true, false, false }, // army
		{ true, false, true }, // army and enemy
		{ false, false, false }, // owned object
		{ false, true, false }, // garrison
		{ false, true, true }, // garrison and enemy
		{ true, true, false }, // garrison and visitor
	};

	assert(context >= 0 && context < k_script_context_count);
	assert(target >= 0 && target < k_script_army_target_count);
	return k_valid[context][target];
}

// Dead in retail (never called).
bool is_valid(t_script_context context, t_script_player_target target)
{
	static bool const k_valid[k_script_context_count][k_script_player_target_first_color] =
	{
		{ true, false, false }, // hero
		{ true, false, true }, // hero and enemy
		{ true, false, false }, // town
		{ true, false, true }, // town and enemy
		{ true, false, false }, // town and visitor
		{ false, true, false }, // adv object
		{ false, true, false }, // global
		{ false, true, false }, // seer's hut
		{ false, true, false }, // quest guard
		{ false, true, false }, // quest gate
		{ true, false, false }, // army
		{ true, false, true }, // army and enemy
		{ true, true, false }, // owned object
		{ true, false, false }, // garrison
		{ true, false, true }, // garrison and enemy
		{ true, false, false }, // garrison and visitor
	};

	assert(context >= 0 && context < k_script_context_count);
	assert(target >= 0 && target < k_script_player_target_count);
	if (target >= k_script_player_target_first_color)
		return true;
	return k_valid[context][target];
}
