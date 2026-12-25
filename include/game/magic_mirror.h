// Spells that a magic mirror throws back.
#ifndef MAGIC_MIRROR_H
#define MAGIC_MIRROR_H

#include <string>

#include "counted_ptr.h"
#include "handler.h"
#include "spell.h"

class t_combat_creature;
class t_combat_spell;
class t_window;

// Shows the mirror of the creature, which throws the spell back at its caster.
class t_mirror_spell_action : public t_handler_base
{
public:
	t_mirror_spell_action(t_counted_ptr<t_combat_creature> creature, t_combat_spell* spell, int power);

	virtual void operator()();

protected:
	t_counted_ptr<t_combat_creature> m_creature;
	int                              m_power;
	t_counted_ptr<t_combat_spell>    m_spell;
}; // SIZE(t_mirror_spell_action, 0x18)

// Casts the spell of the mirror when the mirror has been shown.
class t_mirror_spell_handler : public t_handler_base_1<t_window*>
{
public:
	t_mirror_spell_handler(t_counted_ptr<t_combat_creature> creature, t_combat_spell* spell, int power);

	virtual void operator()(t_window*);

protected:
	t_counted_ptr<t_combat_creature> m_creature;
	int                              m_power;
	t_counted_ptr<t_combat_spell>    m_spell;
}; // SIZE(t_mirror_spell_handler, 0x18)

// Casts the spell on the target. If the target has a magic mirror, the caster gets it as well.
// Without a text the one of the spell is used.
void cast_and_mirror(t_combat_creature* caster, t_combat_creature* target, t_spell spell, std::string text);

#endif
