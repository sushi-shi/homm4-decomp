// The attack of a creature on another one in combat.
//
// Evidence: partial, only what t_battlefield needs. The unit attack has the functions; the
// constructor 0x00552bf0 shows the layout, the names of the members are guesses.
#ifndef ATTACK_H
#define ATTACK_H

#include "counted_ptr.h"
#include "external_string.h"

class t_abstract_combat_object;
class t_battlefield;
class t_combat_creature;

extern t_external_string const k_combat_action_cause_effect; // %spell is the effect

class t_attack
{
public:
	t_attack(t_battlefield& battlefield, t_combat_creature* attacker, t_abstract_combat_object* target, bool is_ranged, int damage);

	void check_vampirism();
	void resolve();

protected:
	void check_random_curse();
	void check_stone_gaze();

private:
	t_counted_ptr<t_combat_creature>        m_attacker;
	t_battlefield*                          m_battlefield;
	int                                     m_damage;
	t_counted_ptr<t_abstract_combat_object> m_target;
	int                                     m_attacker_count; // how many creatures the attacker has
	bool                                    m_is_ranged;
}; // SIZE(t_attack, 0x18)

#endif
