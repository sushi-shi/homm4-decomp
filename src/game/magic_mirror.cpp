#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): nothing uses these names. With them the type
// information and the adjustors of this file stand in the original's order.
extern int q_1_name, q_2_name, q_3_name, q_4_name, q_5_name, q_6_name, q_7_name, q_8_name, q_9_name, q_10_name, q_11_name;

#include "magic_mirror.h"

#include "attack.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_creature.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "external_string.h"
#include "replace_keywords.h"
#include "spell_properties.h"

VA(0x007654b0, 0xcb)
t_mirror_spell_action::t_mirror_spell_action(t_counted_ptr<t_combat_creature> creature, t_combat_spell* spell, int power)
{
	m_creature = creature;
	m_spell = spell;
	m_power = power;
}

VA(0x00765630, 0x19c)
void t_mirror_spell_action::operator()()
{
	t_handler_1<t_window*>  handler;
	t_battlefield&          battlefield = m_creature->get_battlefield();
	t_combat_action_message message(*m_creature, m_spell->get_action_text(true), k_combat_action_message_priority_2);

	handler = new t_mirror_spell_handler(m_creature, m_spell, m_power);
	battlefield.start_animation(*m_creature, k_spell_magic_mirror, handler, message);
}

VA(0x007657d0, 0xcb)
t_mirror_spell_handler::t_mirror_spell_handler(t_counted_ptr<t_combat_creature> creature, t_combat_spell* spell, int power)
{
	m_creature = creature;
	m_spell = spell;
	m_power = power;
}

VA(0x00765950, 0x8b)
void t_mirror_spell_handler::operator()(t_window*)
{
	t_battlefield& battlefield = m_creature->get_battlefield();

	if (m_creature->get_number() > 0)
		m_spell->execute_mirror_spell(m_creature, (m_power + 1) / 2);
	battlefield.update_state();
}

VA(0x00765c70, 0x12d)
static std::string get_effect_text(t_spell spell)
{
	return replace_keywords(k_combat_action_cause_effect, "%spell", get_short_spell_name(spell));
}

VA(0x007659e0, 0x285)
void cast_and_mirror(t_combat_creature* caster, t_combat_creature* target, t_spell spell, std::string text)
{
	if (text.empty())
		text = get_effect_text(spell);

	t_combat_action_message message(*caster, text, k_combat_action_message_priority_2);
	bool                    is_mirrored = target->has_magic_mirror();
	t_battlefield&          battlefield = caster->get_battlefield();
	int                     power = caster->get_spell_power(spell);

	if (battlefield.cast_spell(*caster, *target, spell, message, power) && is_mirrored && caster->get_number() > 0
	    && can_affect(spell, *caster))
	{
		t_counted_ptr<t_combat_spell> combat_spell = create_combat_spell(battlefield, spell);

		combat_spell->set_caster(caster);
		battlefield.add_action(new t_mirror_spell_action(target, combat_spell, power), false);
	}
}
