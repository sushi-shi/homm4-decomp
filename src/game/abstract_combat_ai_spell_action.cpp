#include "precompiled.h"

#include "abstract_combat_ai_spell_action.h"

#include "battlefield.h"
#include "can_cast.h"
#include "combat_ai.h"
#include "combat_creature.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "va.h"

#include <assert.h>

VA(0x0040bb60, 0x2a)
void t_combat_ai_spell_action::perform_action()
{
	m_battlefield.set_spell(m_spell);
	m_spell->ai_cast_spell();
}

void t_combat_ai_spell_action::weigh_action(t_combat_ai const& ai)
{
}

VA(0x0040bc10, 0x119)
double get_cancel_value(t_battlefield& battlefield, t_combat_creature const& creature, t_spell_list const& spells)
{
	t_spell_list::const_iterator  iter = spells.begin();
	t_spell_list::const_iterator  end = spells.end();
	t_counted_ptr<t_combat_spell> spell;
	double                        value = 0.0;
	t_combat_creature*            caster = battlefield.get_acting_creature();

	for (; iter != end; ++iter)
	{
		spell = create_combat_spell(battlefield, *iter);
		assert(spell != 0);
		if (spell == 0)
			continue;
		spell->set_caster(caster);
		value += spell->get_cancel_weight(creature);
	}
	return value;
}

VA(0x0040bdb0, 0x1aa)
double get_damage_spell_weight(t_combat_creature const& caster, t_combat_creature const& target, t_spell spell)
{
	int            power = caster.get_spell_power(spell, -1);
	int            damage = target.modify_spell_damage(&caster, power, spell);
	t_battlefield& battlefield = caster.get_battlefield();

	if (!spellcasting_is_worthwhile(battlefield, caster.get_controller()))
		return 0.0;
	if (damage > target.get_total_hits(false, k_spell_none))
		damage = target.get_total_hits(false, k_spell_none);

	double value = target.get_ai_value(damage);

	value += t_combat_ai::get_zoc_change_weight(damage, target, false, 0);
	if (target.belongs_to_defender() == caster.get_controller())
		value = -value;
	if (target.has_magic_mirror() && can_affect(target, spell, caster))
	{
		int mirrored_damage = caster.modify_spell_damage(&caster, power / 2, spell);

		if (mirrored_damage > caster.get_total_hits(false, k_spell_none))
			mirrored_damage = caster.get_total_hits(false, k_spell_none);
		value -= caster.get_ai_value(mirrored_damage);
		value -= t_combat_ai::get_zoc_change_weight(mirrored_damage, caster, false, 0);
	}
	return value;
}
