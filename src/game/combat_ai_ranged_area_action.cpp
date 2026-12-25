#include "precompiled.h"

#include "combat_ai_ranged_area_action.h"

#include "battlefield.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_random_number_generator.h"
#include "va.h"

#include <iostream>

// Retail bug: it counts one shot, also for a creature that shoots twice (the gargantuan), where
// project_ranged_damage, which weighs the shot at a single target, counts all.
//
// Evidence: up to the debug build the harm to a friend was multiplied by itself, value *= -value,
// so it grew with its square.
VA(0x005e7050, 0x12e)
void t_combat_ai_ranged_area_action::weigh_action(t_combat_ai const& ai)
{
	if (has_been_weighed())
		return;

	t_battlefield&                        battlefield = m_battlefield; // Dead in retail (never read)
	t_combat_creature const&              actor = ai.get_actor();
	t_combat_creature_set const&          creatures = m_target->get_affected_list();
	double                                weight = 0.0;
	unsigned int                          target_ids = 0;
	t_combat_creature_set::const_iterator iter = creatures.begin();

	for (; iter != creatures.end(); iter++)
	{
		t_combat_creature const& target = **iter;
		int                      damage = actor.get_ranged_damage(target, 0, 0);
		double                   value = target.get_ai_value(damage);

		value += t_combat_ai::get_zoc_change_weight(damage, target, false, 0);
		if (target.belongs_to_defender() == actor.get_controller())
			value *= -2.0;
		weight += value;
		target_ids = target_ids >> 31 | target_ids << 1 | target.get_creature_id();
	}
	set_weight(weight, target_ids, actor.get_creature_id(), k_combat_random_ai_ranged_area);
}

// Shoots at any of the points: they all hit the same creatures.
VA(0x005e7180, 0x78)
void t_combat_ai_ranged_area_action::perform_action()
{
	t_battlefield&                      battlefield = m_battlefield;
	t_map_point_2d                      point;
	int                                 count = 0;
	t_map_point_2d_list const&          points = m_target->get_point_list();

	assert(!points.empty());

	t_map_point_2d_list::const_iterator iter;

	for (iter = points.begin(); iter != points.end(); iter++)
	{
		count++;
		if (battlefield.get_random()(count, (*iter).column ^ (*iter).row,
		                             battlefield.get_acting_creature()->get_creature_id(), k_combat_random_ai_point) == 0)
			point = *iter;
	}
	battlefield.begin_ranged_attack(point);
}
