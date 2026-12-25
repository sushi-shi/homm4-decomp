// The spells that work on every creature of a side, or on all of them.
#ifndef MASS_SPELL_H
#define MASS_SPELL_H

#include "combat_spell.h"
#include "combat_target.h"
#include "counted_ptr.h"

class t_external_string;

extern t_external_string const k_text_no_effect;

// Works on every creature that the spell can affect. The player does not choose a target.
class t_mass_spell_base : public t_combat_spell
{
public:
	t_mass_spell_base(t_battlefield& battlefield, t_spell spell);

	virtual bool          begin_casting();
	virtual void          begin_remote_casting(t_combat_target_list const& targets);
	virtual void          execute(t_combat_creature& target);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual void          initiate_remote_casting();

	virtual bool spell_can_affect(t_combat_creature const& caster, t_combat_creature const& target) const;
}; // SIZE(t_mass_spell_base, 0x38)

// Casts a spell for a single target on all of them.
class t_mass_spell : public t_mass_spell_base
{
public:
	t_mass_spell(t_battlefield& battlefield, t_spell spell, t_spell base_spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                       bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
	virtual bool   spell_can_affect(t_combat_creature const& caster, t_combat_creature const& target) const;

protected:
	t_spell                       m_base_spell;
	t_counted_ptr<t_combat_spell> m_spell_for_one;
}; // SIZE(t_mass_spell, 0x40)

#endif
