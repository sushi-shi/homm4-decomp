// The attack of a creature on another one in combat.
#ifndef ATTACK_H
#define ATTACK_H

#include "fixed_ints.h"
#include "counted_ptr.h"

class t_abstract_combat_object;
class t_battlefield;
class t_combat_creature;
class t_external_string;

extern t_external_string const k_combat_action_cause_effect; // %spell is the effect

class t_attack
{
public:
	t_attack(t_battlefield& battlefield, t_combat_creature* attacker, t_abstract_combat_object* target, bool is_ranged, i32 damage);

	void check_vampirism();
	void resolve();

protected:
	void check_random_curse();
	void check_stone_gaze();

private:
	t_counted_ptr<t_combat_creature>        m_attacker;
	t_battlefield*                          m_battlefield;
	i32                                     m_damage;
	t_counted_ptr<t_abstract_combat_object> m_target;
	i32                                     m_attacker_count; // how many creatures the attacker has
	bool                                    m_is_ranged;
};

#endif
