// The computer player's plan to cast a spell, and what the units with spells use
// to weigh such a plan.
//
// Evidence: nothing reads m_unknown_28, and no caller gives a value for it. The debug map has
// the second number of the constructor of t_combat_ai_spell_single_action, without a name. The
// classes write no destructor: 0x005dfd80, 0x00716fd0 and 0x00615160 store no table of their own.
#ifndef ABSTRACT_COMBAT_AI_SPELL_ACTION_H
#define ABSTRACT_COMBAT_AI_SPELL_ACTION_H

#include "abstract_combat_ai_action.h"
#include "counted_ptr.h"

class t_combat_spell;

class t_abstract_combat_ai_spell_action : public t_abstract_combat_ai_action
{
public:
	t_abstract_combat_ai_spell_action(t_battlefield& battlefield, t_counted_ptr<t_combat_spell> spell, bool never_use, double weight);
	t_abstract_combat_ai_spell_action(t_battlefield& battlefield, t_counted_ptr<t_combat_spell> spell, bool never_use, double weight,
	                                  double unknown);
	// FLAGGED FOR CLEANUP (accepted for 100%): a constructor without a weight. Nobody calls it.
	//
	// Evidence: in Complete's combat_ai the destructor of this class stands in front of
	// get_caster() of the spell, 0x005dfde0. So the class has one more inline function that needs
	// the destructor and is read in front of combat_spell.h. This form is that of
	// t_abstract_combat_ai_action, whose constructor for a plan that nobody has weighed yet is
	// used by five other plans.
	t_abstract_combat_ai_spell_action(t_battlefield& battlefield, t_counted_ptr<t_combat_spell> spell)
		: t_abstract_combat_ai_action(battlefield), m_spell(spell), m_unknown_28(std::numeric_limits<double>::quiet_NaN())
	{
	}

protected:
	t_counted_ptr<t_combat_spell> m_spell;
	double                        m_unknown_28; // Dead in retail (never read): not a number for every plan of the game
}; // SIZE(t_abstract_combat_ai_spell_action, 0x30)

// Casts a spell that knows its target already.
class t_combat_ai_spell_action : public t_abstract_combat_ai_spell_action
{
public:
	t_combat_ai_spell_action(t_battlefield& battlefield, t_counted_ptr<t_combat_spell> spell, double weight)
		: t_abstract_combat_ai_spell_action(battlefield, spell, false, weight)
	{
	}

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);
}; // SIZE(t_combat_ai_spell_action, 0x30)

// Evidence: the functions below need the battlefield, the classes above only its name. In the debug
// build the members of t_counted_ptr<t_combat_spell> stand in front of those of
// t_counted_ptr<t_combat_creature> in abstract_combat_ai_spell_action, so m_spell above was read
// before battlefield.h. That the line stands here and the functions are not in a header of their
// own is chosen.
#include "battlefield.h"

// What the end of all these spells is worth to the caster.
double get_cancel_value(t_battlefield& battlefield, t_combat_creature const& creature, t_spell_list const& spells);
double get_damage_spell_weight(t_combat_creature const& caster, t_combat_creature const& target, t_spell spell);

// How much the computer cares for its own creatures: at least 0.2, more the stronger the
// enemy is. Above three times the friendly value it is 0, not 3, and the computer casts
// nothing on its own side.
inline double get_friendly_weighing_factor(double friendly_value, double enemy_value)
{
	if (friendly_value == 0.0)
		return 0.0;

	double ratio = enemy_value / friendly_value;

	if (ratio < 0.2)
		return 0.2;
	if (ratio > 3.0)
		return 0.0;
	return ratio;
}

// What a spell for a creature of this side is worth, compared with one against the enemy.
inline double get_friendly_weighing_factor(t_battlefield& battlefield, bool defender)
{
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	double                  friendly_value = cache.get_total_combat_value(defender);
	double                  enemy_value = cache.get_total_combat_value(!defender);

	return get_friendly_weighing_factor(friendly_value, enemy_value);
}

inline bool spellcasting_is_worthwhile(t_battlefield& battlefield, bool defender)
{
	return battlefield.get_data_cache().spellcasting_is_worthwhile(defender);
}

inline int get_approximate_lifespan(t_battlefield& battlefield, t_combat_creature const& creature)
{
	return battlefield.get_data_cache().get_approximate_lifespan(creature);
}

inline int get_approximate_battle_length(t_battlefield& battlefield)
{
	return battlefield.get_data_cache().get_approximate_battle_length();
}

#endif
