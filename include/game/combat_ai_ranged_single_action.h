// The computer player's plan to shoot at a creature.
#ifndef COMBAT_AI_RANGED_SINGLE_ACTION_H
#define COMBAT_AI_RANGED_SINGLE_ACTION_H

#include "abstract_combat_ai_action.h"
#include "combat_creature.h"
#include "counted_ptr.h"

class t_combat_ai_ranged_single_action : public t_abstract_combat_ai_action
{
public:
	t_combat_ai_ranged_single_action(t_battlefield& battlefield, t_counted_ptr<t_combat_creature> target, int range_factor)
		: t_abstract_combat_ai_action(battlefield), m_target(target), m_range_factor(range_factor)
	{
	}

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);

private:
	static double get_attack_weight(t_combat_creature const& actor, t_combat_creature const& target, int damage);

protected:
	t_counted_ptr<t_combat_creature> m_target;
	int                              m_range_factor; // Dead in retail (never read)
}; // SIZE(t_combat_ai_ranged_single_action, 0x28)

#endif
