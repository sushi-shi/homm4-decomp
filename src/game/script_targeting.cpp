#include "precompiled.h"

#include "script_targeting.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "combat_side.h"
#include "creature_array.h"
#include "owned_adv_object.h"
#include "player.h"

#include <assert.h>

VA(0x00836aa0, 0xd0)
t_hero const* select_hero_by_target(t_script_hero_target target, t_creature_array const* garrison, t_hero const* hero,
                                    t_creature_array const* army, t_creature_array const* other_army)
{
	if (garrison != NULL && army == NULL)
		army = other_army;
	switch (target)
	{
	case k_script_hero_target_this:
		return hero;
	case k_script_hero_target_this_army_any:
		if (army != NULL)
			return army->get_any_hero();
		// Dead in retail (redundant): the other army took the place of `army`, so it is NULL here.
		if (garrison != NULL)
			return other_army != NULL ? other_army->get_any_hero() : NULL;
		return NULL;
	case k_script_hero_target_garrison_any:
		return garrison != NULL ? garrison->get_any_hero() : NULL;
	case k_script_hero_target_opposing_army_any:
		return other_army != NULL ? other_army->get_any_hero() : NULL;
	case k_script_hero_target_this_army_most_powerful:
		return army != NULL ? army->get_strongest_hero() : NULL;
	case k_script_hero_target_garrison_most_powerful:
		return garrison != NULL ? garrison->get_strongest_hero() : NULL;
	case k_script_hero_target_opposing_army_most_powerful:
		return other_army != NULL ? other_army->get_strongest_hero() : NULL;
	case k_script_hero_target_this_army_least_powerful:
		return army != NULL ? army->get_weakest_hero() : NULL;
	case k_script_hero_target_garrison_least_powerful:
		return garrison != NULL ? garrison->get_weakest_hero() : NULL;
	case k_script_hero_target_opposing_army_least_powerful:
		return other_army != NULL ? other_army->get_weakest_hero() : NULL;
	default:
		assert(false);
	}
	return NULL;
}

VA(0x00836b70, 0x22)
t_hero* select_hero_by_target(t_script_hero_target target, t_creature_array* garrison, t_hero* hero,
                              t_creature_array* army, t_creature_array* other_army)
{
	return const_cast<t_hero*>(select_hero_by_target(target, const_cast<t_creature_array const*>(garrison), hero, army,
	                                                 other_army));
}

VA(0x00836ba0, 0x77)
t_player const* select_player_by_target(t_script_player_target target, t_adventure_map const* map,
                                        t_owned_adv_object const* object, t_player const* player,
                                        t_player const* other_player)
{
	switch (target)
	{
	case k_script_player_target_owner:
		if (player != NULL)
			return player;
		return object != NULL ? object->get_owner() : NULL;
	case k_script_player_target_current:
		assert(map != NULL);
		return map != NULL ? &map->get_current_player() : NULL;
	case k_script_player_target_opposing:
		return other_player;
	default:
		assert(map != NULL && target >= k_script_player_target_first_color);
		return map != NULL ? map->get_player(get_player_color(target)) : NULL;
	}
}

VA(0x00836c20, 0x75)
t_player* select_player_by_target(t_script_player_target target, t_adventure_map* map, t_owned_adv_object* object,
                                  t_player* player, t_player* other_player)
{
	return const_cast<t_player*>(select_player_by_target(target, const_cast<t_adventure_map const*>(map), object, player,
	                                                     other_player));
}

VA(0x00836ca0, 0x44)
t_creature_array const* select_creature_array_by_target(t_script_stack_target target, t_creature_array const* garrison,
                                                        t_creature_array const* army,
                                                        t_creature_array const* other_army)
{
	switch (target)
	{
	case k_script_stack_target_this:
		assert(false);
		return NULL;
	case k_script_stack_target_garrison:
		return garrison;
	case k_script_stack_target_this_army:
		if (army != NULL)
			return army;
		return garrison != NULL ? other_army : NULL;
	case k_script_stack_target_opposing_army:
		return other_army;
	default:
		assert(false);
	}
	return NULL;
}

VA(0x00836cf0, 0x44)
t_creature_array* select_creature_array_by_target(t_script_stack_target target, t_creature_array* garrison,
                                                  t_creature_array* army, t_creature_array* other_army)
{
	return const_cast<t_creature_array*>(
	    select_creature_array_by_target(target, const_cast<t_creature_array const*>(garrison), army, other_army));
}

VA(0x00836d40, 0x33)
t_creature_array const* select_army_by_target(t_script_army_target target, t_creature_array const* garrison,
                                              t_creature_array const* army, t_creature_array const* other_army)
{
	switch (target)
	{
	case k_script_army_target_this:
		if (army != NULL)
			return army;
		if (garrison != NULL)
			return other_army;
		return NULL;
	case k_script_army_target_garrison:
		return garrison;
	case k_script_army_target_opposing:
		return other_army;
	default:
		assert(false);
	}
	return NULL;
}

t_creature_array* select_army_by_target(t_script_army_target target, t_creature_array* garrison,
                                        t_creature_array* army, t_creature_array* other_army)
{
	return const_cast<t_creature_array*>(
	    select_army_by_target(target, const_cast<t_creature_array const*>(garrison), army, other_army));
}

VA(0x00836d80, 0x42)
void post_execute_validate(t_creature_array* army)
{
	if (army == NULL)
		return;
	army->check_hero_levels(true);

	t_army* adventure_army = army->get_army();

	if (adventure_army != NULL)
		adventure_army->get_adventure_frame()->update_army(adventure_army);
}

VA(0x00836dd0, 0x1aa)
void execute_hero_script(t_hero_scriptable_event event, t_script_context_hero const& context,
                         t_creature_array const* losses)
{
	if (context.adventure_map->is_game_over())
		return;

	bool executed = false;
	int  i;

	// Evidence: the debug build has an assert here. Its length is that of two tests for 0, its
	// words are ours. A second one stands behind the test of the hero and asks a virtual
	// function that returns a bool; which one is not known, the prison is our reading.
	assert(context.army != NULL && context.adventure_map != NULL);
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero* hero = (*context.army)[i].get_hero();

		if (hero != NULL)
		{
			assert(!hero->is_imprisoned());
			if (hero->is_dead())
			{
				// Those who were dead before the battle are left alone.
				if (losses != NULL)
				{
					bool was_dead = true;
					int  j;

					for (j = 0; was_dead && j < t_creature_array::k_size; j++)
					{
						if (losses[k_combat_side_attacker][j].get_const_hero() == hero
						    || losses[k_combat_side_defender][j].get_const_hero() == hero)
							was_dead = false;
					}
					if (was_dead)
						continue;
				}
			}
			else if (event == k_hero_event_lose_combat)
				continue;

			t_script_context_hero hero_context = context;

			hero_context.hero = hero;
			hero->execute_script(event, hero_context);
			executed = true;
			if (context.adventure_map->is_game_over())
				return;
		}
	}
	if (executed)
	{
		t_adventure_frame* frame = context.army->get_adventure_frame();

		frame->update();
		post_execute_validate(context.army);
		post_execute_validate(context.other_army);
		context.adventure_map->process_continuous_events(frame);
	}
}
