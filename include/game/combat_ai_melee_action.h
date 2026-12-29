// The computer player's plan to go to a creature and to hit it.
#ifndef COMBAT_AI_MELEE_ACTION_H
#define COMBAT_AI_MELEE_ACTION_H

#include "abstract_combat_ai_action.h"
#include "abstract_combat_object.h"
#include "attack_angle.h"
#include "counted_ptr.h"
#include "map_point_2d.h"

class t_combat_creature;

class t_combat_ai_melee_action : public t_abstract_combat_ai_action
{
public:
	t_combat_ai_melee_action(t_battlefield& battlefield, t_counted_ptr<t_combat_creature> target, t_attack_angle const& attack_angle,
	                         bool unreachable);

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);

	t_attack_angle const& get_attack_angle() const
	{
		return m_attack_angle;
	}
	int                   get_turns() const
	{
		return m_turns;
	}
	bool                  get_unreachable() const
	{
		return m_unreachable;
	}

private:
	double get_action_weight(t_combat_ai const& ai, bool target_retaliates);

	t_attack_angle                          m_attack_angle;
	bool                                    m_is_obstructed; // something that stands in the way has to go first
	t_map_point_2d                          m_move_target;   // how far the creature can go until then
	t_counted_ptr<t_abstract_combat_object> m_obstacle;      // that it can destroy itself, or NULL
	t_counted_ptr<t_combat_creature>        m_target;
	int                                     m_turns;         // until the attack
	bool                                    m_unreachable;
}; // SIZE(t_combat_ai_melee_action, 0x50)

t_counted_ptr<t_abstract_combat_ai_action> generate_best_melee_action(t_combat_ai& ai);

#endif
