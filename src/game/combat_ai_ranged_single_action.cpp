#include "precompiled.h"

#include "combat_ai_ranged_single_action.h"

#include "ai_combat_data_cache.h"
#include "attackable_object.h"
#include "battlefield.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_random_number_generator.h"
#include "va.h"

#include <iostream>

VA(0x005e7330, 0x112)
void t_combat_ai_ranged_single_action::weigh_action(t_combat_ai const& ai)
{
	if (has_been_weighed())
		return;

	t_battlefield&           battlefield = m_battlefield;
	t_combat_creature const& actor = ai.get_actor();
	t_combat_creature const* victim = 0; // of the shot that comes back
	int                      attacks = actor.get_attacks(true); // Dead in retail (never read)
	int                      retaliation = 0;
	int                      damage = actor.project_ranged_damage(*m_target, retaliation, victim);
	double                   weight = get_attack_weight(actor, *m_target, damage);

	if (retaliation > 0)
	{
		t_ai_combat_data_cache& cache = battlefield.get_data_cache();
		double                  value = victim->get_ai_value(retaliation);
		double                  reduction = cache.get_retaliation_weight_reduction(*m_target, true);

		if (reduction > value)
			value = 0.0;
		else
			value -= reduction;
		weight -= value;
	}
	set_weight(weight, m_target->get_creature_id(), actor.get_creature_id(), k_combat_random_ai_ranged);
}

double t_combat_ai_ranged_single_action::get_attack_weight(t_combat_creature const& actor, t_combat_creature const& target, int damage)
{
	if (damage == 0)
		return 0.0;

	t_battlefield& battlefield = actor.get_battlefield(); // Dead in retail (never read)
	double         weight = target.get_ai_value(damage);

	weight += t_combat_ai::get_zoc_change_weight(damage, target, false, 0);
	return weight;
}

static bool should_wait(t_combat_creature const& creature, t_combat_creature const& target);

VA(0x005e7450, 0x85)
void t_combat_ai_ranged_single_action::perform_action()
{
	t_battlefield& battlefield = m_battlefield;

	if (should_wait(*battlefield.get_acting_creature(), *m_target))
		battlefield.wait_action();
	else
		battlefield.begin_ranged_attack(m_target);
}

// A target that is no danger yet may come nearer first.
static bool should_wait(t_combat_creature const& creature, t_combat_creature const& target)
{
	t_battlefield& battlefield = creature.get_battlefield();

	if (battlefield.get_difficulty() < k_difficulty_advanced)
		return false;
	if (creature.is_waiting())
		return false;
	if (!target.is_awake())
		return true;
	if (battlefield.get_range_factor(creature, target) == 1)
		return false;
	return !threatens_enemies(target);
}
