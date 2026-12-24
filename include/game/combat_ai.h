// The computer player looks here for the best thing that a creature can do in its turn.
//
// Evidence: partial, the functions of generate_* are missing.
#ifndef COMBAT_AI_H
#define COMBAT_AI_H

#include "abstract_combat_ai_action.h"
#include "counted_ptr.h"

class t_combat_creature;

bool threatens_enemies(t_combat_creature const& creature);

class t_combat_ai
{
public:
	// What it is worth that the target loses its hold on the places around it.
	static double get_zoc_change_weight(int damage, t_combat_creature const& target, bool ranged, int unknown);

	void                                       consider_action(t_abstract_combat_ai_action* action);
	t_combat_creature&                         get_actor()
	{
		return m_actor;
	}
	t_combat_creature const&                   get_actor() const
	{
		return m_actor;
	}
	t_counted_ptr<t_abstract_combat_ai_action> get_best_action();

private:
	t_combat_creature&                         m_actor;
	t_counted_ptr<t_abstract_combat_ai_action> m_best_action;
};

#endif
