// The computer player's plan to cast a spell on one creature.
#ifndef COMBAT_AI_SPELL_SINGLE_ACTION_H
#define COMBAT_AI_SPELL_SINGLE_ACTION_H

#include <limits>

#include "abstract_combat_ai_spell_action.h"
#include "combat_spell_single_target.h"

class t_combat_ai_spell_single_action : public t_abstract_combat_ai_spell_action
{
public:
	t_combat_ai_spell_single_action(t_battlefield& battlefield, t_combat_spell_single_target* spell,
	                                t_counted_ptr<t_combat_creature> target, bool never_use,
	                                double weight = std::numeric_limits<double>::quiet_NaN(),
	                                double unknown = std::numeric_limits<double>::quiet_NaN())
		: t_abstract_combat_ai_spell_action(battlefield, spell, never_use, weight, unknown), m_single_target_spell(spell),
		  m_target(target)
	{
	}

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);

protected:
	t_combat_spell_single_target*    m_single_target_spell;
	t_counted_ptr<t_combat_creature> m_target;
}; // SIZE(t_combat_ai_spell_single_action, 0x38)

#endif
