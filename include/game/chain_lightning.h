// The lightning that jumps to the nearest creature it can hit, of either side. Each creature takes
// half of the damage of the one before.
#ifndef CHAIN_LIGHTNING_H
#define CHAIN_LIGHTNING_H

#include "fixed_ints.h"
#include "combat_spell_single_target.h"

class t_chain_lightning : public t_combat_spell_single_target
{
public:
	t_chain_lightning(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, i32 power,
                        bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
};

#endif
