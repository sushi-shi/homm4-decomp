#include "precompiled.h"

#include "steal_enchantment.h"

#include <algorithm>

#include "battlefield.h"
#include "can_cast.h"
#include "combat_action_message.h"
#include "combat_creature.h"
#include "combat_creature_list.h"
#include "combat_spell_registration.h"
#include "external_string.h"
#include "handler.h"
#include "mass_spell.h"
#include "missile_type.h"
#include "replace_keywords.h"
#include "spell_properties.h"

DATA_AT(0x00acee08)
static t_external_string const k_combat_action_steal_enchantment("combat_action.steal_enchantment");

namespace
{
t_combat_spell_registration<t_steal_enchantment> const k_registration(k_spell_steal_enchantment);

// Shows the spell on its new owner when the missile arrives.
class t_receive_spell : public t_handler_base_2<t_counted_ptr<t_combat_creature>, t_map_point_2d>
{
public:
	t_receive_spell(t_counted_ptr<t_combat_creature> creature, t_spell spell, t_combat_action_message message);

	virtual void operator()(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position);

protected:
	t_combat_action_message          m_message;
	t_spell                          m_spell;
	t_counted_ptr<t_combat_creature> m_creature;
}; // SIZE(t_receive_spell, 0x2c)
}

VA(0x00877ce0, 0x147)
t_receive_spell::t_receive_spell(t_counted_ptr<t_combat_creature> creature, t_spell spell, t_combat_action_message message)
{
	m_creature = creature;
	m_spell = spell;
	m_message = message;
}

VA(0x00877f10, 0x68)
void t_receive_spell::operator()(t_counted_ptr<t_combat_creature>, t_map_point_2d)
{
	t_battlefield& battlefield = m_creature->get_battlefield();

	battlefield.start_animation(*m_creature, m_spell, m_message);
}

t_steal_enchantment::t_steal_enchantment(t_battlefield& battlefield, t_spell spell)
	: t_combat_spell_single_target(battlefield, spell)
{
}

double t_steal_enchantment::ai_weight(t_combat_creature const&) const
{
	return 0.0;
}

// Retail bug: check_steal_enchantment asks for a blessing that can be removed, but here any one is
// chosen. If an artifact or another creature gives the target the chosen one (the Life Shield
// gives Death Ward), a creature of the caster gets it and the target keeps it.
VA(0x00878040, 0x66e)
bool t_steal_enchantment::steal(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, bool set_text,
                                t_combat_action_message& message)
{
	t_spell_list const&          active_spells = target->get_active_spells();
	t_spell_list                 spells;
	t_spell_list::const_iterator spell = active_spells.begin();
	t_spell_list::const_iterator end_spell = active_spells.end(); // Dead in retail (never read).

	for (; spell != active_spells.end(); spell++)
	{
		if (check_steal_enchantment(*caster, *spell))
			spells.push_back(*spell);
	}
	if (spells.empty())
		return false;

	int index = m_battlefield.get_random()(spells.size(), target->get_battlefield_id(), caster->get_battlefield_id(),
	                                         k_combat_random_steal_enchantment);

	for (spell = spells.begin(); index-- > 0; spell++)
		;

	t_combat_creature_list           creatures;
	t_combat_creature_list::iterator creature = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();

	for (; creature != end; creature++)
	{
		if ((*creature)->get_number() == 0)
			continue;
		if ((*creature)->get_controller() != caster->get_controller())
			continue;
		if (can_affect(*spell, **creature))
			creatures.push_back(*creature);
	}
	if (creatures.empty())
		return false;
	index = m_battlefield.get_random()(creatures.size(), target->get_battlefield_id(), caster->get_battlefield_id(),
	                                         k_combat_random_receive_enchantment);
	for (creature = creatures.begin(); index-- > 0; creature++)
		;

	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;

	if (set_text)
	{
		message.set_creature(*caster);
		message.set_text(replace_keywords(k_combat_action_steal_enchantment, "%spell", get_short_spell_name(*spell)));
		message.set_priority(k_combat_action_message_priority_highest);
	}
	(*creature)->set_spell(*spell, message, target->get_effect_power(*spell), k_spell_source_cast);
	if (*spell == k_spell_martyr)
		(*creature)->set_martyr_protector(target->get_martyr_protector());
	handler = new t_receive_spell(*creature, *spell, message);
	target->clear_spell(*spell, message);
	m_battlefield.launch_missile(k_missile_mana, *target, target->get_body_center(), (*creature)->get_body_center(), handler,
	                             message);
	return true;
}

VA(0x008786d0, 0x1b0)
bool t_steal_enchantment::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int, bool)
{
	t_combat_action_message message;

	if (!steal(caster, target, true, message))
		return false;
	m_battlefield.start_animation(*target, k_spell_steal_enchantment, message);
	return true;
}

double t_steal_enchantment::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}

namespace
{
// Takes the enchantments of all enemies.
class t_steal_all : public t_mass_spell_base
{
public:
	t_steal_all(t_battlefield& battlefield, t_spell spell);

	virtual void   execute(t_combat_creature& target);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_steal_all, 0x38)

t_combat_spell_registration<t_steal_all> const k_steal_all_registration(k_spell_steal_all_enchantments);
}

t_steal_all::t_steal_all(t_battlefield& battlefield, t_spell spell)
	: t_mass_spell_base(battlefield, spell)
{
}

VA(0x00878950, 0x24c)
void t_steal_all::execute(t_combat_creature&)
{
	t_counted_ptr<t_steal_enchantment> spell;
	t_combat_creature_list             done;
	t_combat_action_message            message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);

	spell = new t_steal_enchantment(m_battlefield, k_spell_steal_enchantment);
	spell->set_cast_spell(m_spell);
	pay_cost();
	while (true)
	{
		t_combat_creature_list::iterator target = m_battlefield.creatures_begin();
		t_combat_creature_list::iterator end = m_battlefield.creatures_end();

		for (; target != end; target++)
		{
			if ((*target)->get_number() == 0)
				continue;
			if ((*target)->get_controller() == m_caster->get_controller())
				continue;
			if (can_cast_on(*target, NULL))
				break;
		}
		if (target == end)
			return;
		if (std::find(done.begin(), done.end(), *target) == done.end())
		{
			m_battlefield.start_animation(**target, k_spell_steal_enchantment, message);
			done.push_back(*target);
		}
		spell->steal(m_caster, *target, false, message);
	}
}

double t_steal_all::get_cancel_weight(t_combat_creature const&) const
{
	return 0.0;
}
