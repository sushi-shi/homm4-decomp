// The objects that flinch and take their damage when the key frame of an attack is shown.
#include "precompiled.h"
#include "combat_flinch.h"

#include "attackable_object.h"
#include "combat_creature.h"
#include "va.h"

VA(0x005FC5A0, 0xF7)
void t_combat_flinch::add(t_attackable_object& target, bool only_check_robe)
{
	t_flincher flincher;

	flincher.m_object = const_cast<t_abstract_combat_object*>(target.get_const_object());
	flincher.m_only_check_robe = only_check_robe;
	m_flinchers.push_back(flincher);
}

VA(0x005FC6A0, 0x6D)
void t_combat_flinch::operator()(t_combat_creature& creature)
{
	t_battlefield&            battlefield = creature.get_battlefield();
	t_flincher_list::iterator stop = m_flinchers.end();
	t_flincher_list::iterator it;

	for (it = m_flinchers.begin(); it != stop; it++)
	{
		t_attackable_object& target = *it->m_object->get_attackable_object();

		if (it->m_only_check_robe)
			target.check_guardian_robe();
		else
		{
			if (!target.check_guardian_robe())
				target.flinch(m_attacker, m_message);
			target.apply_damage(battlefield, true);
		}
	}
}
