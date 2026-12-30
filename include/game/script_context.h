// What a script of the adventure map runs on: a hero, a town, an object, an army or the whole map.
//
// Actions get a t_script_context_... and may change what it points to; expressions get the
// t_expression_context_... made from it, with pointers to constant objects.
//
// Evidence: the debug map has the classes and the arguments of their constructors. The order of the
// members comes from the callers of t_abstract_script_action::execute and from the conversions in
// script_conditional_action. The names of the members and of this header are ours.
#ifndef SCRIPT_CONTEXT_H
#define SCRIPT_CONTEXT_H

#include "adv_map_point.h"

class t_adventure_map;
class t_adventure_object;
class t_creature_array;
class t_hero;
class t_owned_adv_object;
class t_player;
class t_town;

struct t_script_context_global
{
	t_script_context_global(t_adventure_map* new_adventure_map)
		: adventure_map(new_adventure_map)
	{
	}

	t_adventure_map* adventure_map;
};

struct t_script_context_object
{
	t_script_context_object(t_adventure_map* new_adventure_map, t_owned_adv_object* new_object)
		: adventure_map(new_adventure_map), object(new_object)
	{
	}

	t_adventure_map*    adventure_map;
	t_owned_adv_object* object;
};

struct t_script_context_army
{
	t_script_context_army(t_adventure_map* new_adventure_map, t_creature_array* new_army, t_player* new_player,
	                      t_creature_array* new_other_army, t_player* new_other_player,
	                      t_adv_map_point const* new_location, t_adventure_object* new_object)
		: army(new_army), player(new_player), adventure_map(new_adventure_map), other_army(new_other_army),
		  other_player(new_other_player), object(new_object)
	{
		if (new_location != NULL)
			location = *new_location;
	}

	t_creature_array*   army;
	t_player*           player;
	t_adv_map_point     location;
	t_adventure_map*    adventure_map;
	t_creature_array*   other_army;
	t_player*           other_player;
	t_adventure_object* object;
};

struct t_script_context_hero
{
	t_script_context_hero(t_adventure_map* new_adventure_map, t_hero* new_hero, t_creature_array* new_army,
	                      t_player* new_player, t_creature_array* new_other_army, t_player* new_other_player,
	                      t_adv_map_point const* new_location)
		: army(new_army), player(new_player), hero(new_hero), adventure_map(new_adventure_map),
		  other_army(new_other_army), other_player(new_other_player)
	{
		if (new_location != NULL)
			location = *new_location;
	}

	t_creature_array* army;
	t_player*         player;
	t_hero*           hero;
	t_adv_map_point   location;
	t_adventure_map*  adventure_map;
	t_creature_array* other_army;
	t_player*         other_player;
};

struct t_script_context_town
{
	t_script_context_town(t_adventure_map* new_adventure_map, t_owned_adv_object* new_object,
	                      t_creature_array* new_army, t_creature_array* new_other_army, t_player* new_other_player,
	                      t_adv_map_point const* new_location, t_town* new_town)
		: adventure_map(new_adventure_map), object(new_object), army(new_army), other_army(new_other_army),
		  other_player(new_other_player), town(new_town)
	{
		if (new_location != NULL)
			location = *new_location;
	}

	t_adv_map_point     location;
	t_adventure_map*    adventure_map;
	t_owned_adv_object* object;
	t_creature_array*   army;
	t_creature_array*   other_army;
	t_player*           other_player;
	t_town*             town;
};

struct t_expression_context_global
{
	t_expression_context_global(t_adventure_map const* new_adventure_map)
		: adventure_map(new_adventure_map)
	{
	}
	t_expression_context_global(t_script_context_global const& context)
		: adventure_map(context.adventure_map)
	{
	}

	t_adventure_map const* adventure_map;
};

struct t_expression_context_object
{
	t_expression_context_object(t_script_context_object const& context)
		: adventure_map(context.adventure_map), object(context.object)
	{
	}

	t_adventure_map const*    adventure_map;
	t_owned_adv_object const* object;
};

struct t_expression_context_army
{
	t_expression_context_army(t_adventure_map const* new_adventure_map, t_creature_array const* new_army,
	                          t_player const* new_player, t_creature_array const* new_other_army,
	                          t_player const* new_other_player, t_adv_map_point const* new_location)
		: army(new_army), player(new_player), adventure_map(new_adventure_map), other_army(new_other_army),
		  other_player(new_other_player)
	{
		if (new_location != NULL)
			location = *new_location;
	}
	t_expression_context_army(t_script_context_army const& context)
	{
		adventure_map = context.adventure_map;
		army = context.army;
		player = context.player;
		other_army = context.other_army;
		other_player = context.other_player;
		location = context.location;
	}

	t_creature_array const* army;
	t_player const*         player;
	t_adv_map_point         location;
	t_adventure_map const*  adventure_map;
	t_creature_array const* other_army;
	t_player const*         other_player;
};

struct t_expression_context_hero
{
	// Retail bug: the location is not copied, so an expression for a hero has the cell 0, 0, 0. No
	// expression asks for it.
	t_expression_context_hero(t_script_context_hero const& context)
	{
		adventure_map = context.adventure_map;
		hero = context.hero;
		army = context.army;
		player = context.player;
		other_army = context.other_army;
		other_player = context.other_player;
	}

	t_creature_array const* army;
	t_player const*         player;
	t_hero const*           hero;
	t_adv_map_point         location;
	t_adventure_map const*  adventure_map;
	t_creature_array const* other_army;
	t_player const*         other_player;
};

struct t_expression_context_town
{
	t_expression_context_town(t_script_context_town const& context)
	{
		adventure_map = context.adventure_map;
		object = context.object;
		army = context.army;
		other_army = context.other_army;
		other_player = context.other_player;
		town = context.town;
		location = context.location;
	}

	t_creature_array const*   army;
	t_adv_map_point           location;
	t_owned_adv_object const* object;
	t_adventure_map const*    adventure_map;
	t_creature_array const*   other_army;
	t_player const*           other_player;
	t_town const*             town;
};

#endif
