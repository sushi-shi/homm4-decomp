// Spells that a magic mirror throws back.
//
// Evidence: partial, what other units use.
#ifndef MAGIC_MIRROR_H
#define MAGIC_MIRROR_H

#include <string>

#include "counted_ptr.h"
#include "handler.h"
#include "spell.h"

class t_combat_creature;
class t_combat_spell;

// Casts the spell of the creature on the caster.
class t_mirror_spell_action : public t_handler_base
{
public:
	t_mirror_spell_action(t_counted_ptr<t_combat_creature> creature, t_combat_spell* spell, int power);

	virtual void operator()();

protected:
	t_counted_ptr<t_combat_creature> m_creature;
	int                              m_power;
	t_counted_ptr<t_combat_spell>    m_spell;
};

// Casts the spell on the target. If the target has a magic mirror, the caster gets it as well. Without a text the
// one of the spell is used.
void cast_and_mirror(t_combat_creature* caster, t_combat_creature* target, t_spell spell, std::string text);

#endif
