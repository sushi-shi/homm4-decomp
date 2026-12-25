#include "precompiled.h"

#include "combat_ai_spell_single_action.h"

#include "battlefield.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_random_number_generator.h"
#include "va.h"

#include <iostream>

VA(0x005e7610, 0xaf)
void t_combat_ai_spell_single_action::weigh_action(t_combat_ai const& ai)
{
	if (has_been_weighed())
		return;

	t_battlefield&     battlefield = m_battlefield;
	t_combat_creature* caster = battlefield.get_acting_creature();

	m_single_target_spell->set_target(m_target);
	m_single_target_spell->set_caster(caster);

	double weight = m_single_target_spell->ai_weight(*m_target);

	if (weight <= 0.0)
		m_never_use = true;
	set_weight(weight, m_target->get_creature_id(), ai.get_actor().get_creature_id(), k_combat_random_ai_spell_target);
}

VA(0x005e7740, 0x4c)
void t_combat_ai_spell_single_action::perform_action()
{
	t_battlefield& battlefield = m_battlefield;

	m_single_target_spell->set_target(m_target);
	battlefield.set_spell(m_spell);
	battlefield.begin_spell(m_target);
}
