// The spells that bring new creatures to the battlefield.
#ifndef SUMMONING_SPELL_H
#define SUMMONING_SPELL_H

#include "combat_spell.h"
#include "counted_ptr.h"
#include "creature_type.h"

class t_combat_creature;

class t_summoning_spell : public t_combat_spell
{
public:
	t_summoning_spell(t_battlefield& battlefield, t_spell spell) : t_combat_spell(battlefield, spell)
	{
	}

	virtual bool          begin_casting();
	virtual void          begin_remote_casting(std::list<t_combat_target> const& targets);
	virtual bool          cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                              bool mirrored);
	virtual void          execute(t_combat_creature& caster);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double        get_cancel_weight(t_combat_creature const& target) const;
	virtual void          initiate_remote_casting();

protected:
	t_counted_ptr<t_combat_creature> m_creature; // new, or from an earlier spell
}; // SIZE(t_summoning_spell, 0x3c)

double get_summoning_value(t_combat_creature const& caster, t_combat_creature const& target, t_creature_type type, int number);
// Looks for a free place beside the caster. Returns false if there is none.
bool   place_summoned_creature(t_combat_creature const& caster, t_combat_creature* creature);

#endif
