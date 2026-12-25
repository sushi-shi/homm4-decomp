// What can be hit in a combat.
#include "precompiled.h"
#include "battlefield.h" // in front: the order of the calls in add_damage depends on the number of functions declared before
#include "attackable_object.h"

#include "attack_angle.h"
#include "battlefield_size.h"
#include "va.h"

void t_attackable_object::add_poison(int damage, t_combat_creature const& attacker)
{
}

void t_attackable_object::check_blocking()
{
}

VA(0x00555ec0, 0x1f)
t_attack_angle_list const& t_attackable_object::get_attack_angles(t_battlefield const& battlefield)
{
	return battlefield.get_data_cache().get_attack_angles(*battlefield.get_acting_creature(), *this, false);
}

VA(0x00555ee0, 0xf)
bool t_attackable_object::has_ability(t_creature_ability ability) const
{
	return ability == k_ability_mechanical;
}

bool t_attackable_object::is_blocking_attack() const
{
	return false;
}

bool t_attackable_object::is_giant() const
{
	return false;
}

bool t_attackable_object::is_gate() const
{
	return false;
}

VA(0x00555ef0, 0x1e3)
int t_attackable_object::add_damage(int damage, t_combat_creature* attacker, bool luck_applies, bool is_permanent,
                                    t_combat_action_message const& message)
{
	int hits_left = get_total_hits(false, k_spell_none) - m_new_damage;

	if (hits_left < 0)
		hits_left = 0;
	if (damage > hits_left)
		damage = hits_left;
	m_new_damage += damage;
	if (!m_damage_message.is_displayable() || m_damage_message.get_priority() <= message.get_priority())
		m_damage_message = message;
	return damage;
}

bool t_attackable_object::begin_panic(t_combat_creature const& attacker)
{
	return false;
}

VA(0x005560e0, 0x5)
bool t_attackable_object::can_retaliate(t_combat_creature const& attacker, bool ranged, int time) const
{
	return false;
}

VA(0x005560f0, 0x62)
bool t_attackable_object::is_awake() const
{
	return is_alive() && !is_active(k_spell_blind) && !is_active(k_spell_frozen) && !is_active(k_spell_stun);
}

VA(0x00556160, 0x8)
void t_attackable_object::on_battlefield_destruction_attackable_object()
{
	m_damage_message.clear();
}

void t_attackable_object::preload_flinch(t_combat_creature const& attacker)
{
}

void t_attackable_object::flinch(t_combat_creature const& attacker, t_combat_action_message const& message)
{
}

bool t_attackable_object::check_guardian_robe()
{
	return false;
}
