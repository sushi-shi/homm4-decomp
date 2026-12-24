// The computer player's plan to cast a spell, and what the units with spells use to weigh such a plan.
//
// Evidence: partial. The meaning of m_unknown_28 is not known.
#ifndef ABSTRACT_COMBAT_AI_SPELL_ACTION_H
#define ABSTRACT_COMBAT_AI_SPELL_ACTION_H

#include "abstract_combat_ai_action.h"
#include "abstract_combat_creature.h"
#include "combat_spell.h"
#include "counted_ptr.h"

extern double const k_never_use_weight; // the name is a guess

class t_abstract_combat_ai_spell_action : public t_abstract_combat_ai_action
{
public:
	t_abstract_combat_ai_spell_action(t_battlefield& battlefield, t_counted_ptr<t_combat_spell> spell, bool never_use, double weight,
	                                  double unknown);

protected:
	t_counted_ptr<t_combat_spell> m_spell;
	double                        m_unknown_28;
};

// What the end of all these spells is worth to the caster.
double get_cancel_value(t_battlefield& battlefield, t_combat_creature const& creature, t_spell_list const& spells);
double get_damage_spell_weight(t_combat_creature const& caster, t_combat_creature const& target, t_spell spell);

#endif
