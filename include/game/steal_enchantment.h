// Takes a blessing from an enemy and gives it to a creature of the own side.
#ifndef STEAL_ENCHANTMENT_H
#define STEAL_ENCHANTMENT_H

#include "combat_spell_single_target.h"

class t_steal_enchantment : public t_combat_spell_single_target
{
public:
	t_steal_enchantment(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
	{
	}

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                       bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;

	bool steal(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, bool set_text,
	           t_combat_action_message& message); // false: there is nothing to steal, or nobody to give it to
};

#endif
