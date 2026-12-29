// The computer player's plan to go somewhere without an attack.
#ifndef COMBAT_AI_MOVE_ACTION_H
#define COMBAT_AI_MOVE_ACTION_H

#include "abstract_combat_ai_action.h"
#include "combat_random_number_generator.h"
#include "counted_ptr.h"
#include "map_point_2d.h"

class t_combat_creature;

class t_combat_ai_move_action : public t_abstract_combat_ai_action
{
public:
	t_combat_ai_move_action(t_battlefield& battlefield, t_map_point_2d point, double weight, int creature_id)
		: t_abstract_combat_ai_action(battlefield, false, weight, point.column ^ point.row, creature_id, k_combat_random_ai_move), m_point(point)
	{
	}

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);

	static void perform_move(t_battlefield& battlefield, t_map_point_2d point);

protected:
	t_map_point_2d m_point;
}; // SIZE(t_combat_ai_move_action, 0x28)

// NULL if the creature has no such place to go.
t_counted_ptr<t_abstract_combat_ai_action> generate_hide_in_castle_action(t_combat_creature const& creature);
t_counted_ptr<t_abstract_combat_ai_action> generate_move_to_tower_action(t_combat_creature const& creature);
t_counted_ptr<t_abstract_combat_ai_action> generate_move_to_wall_action(t_combat_creature const& creature);
void                                       generate_move_actions(t_combat_ai& ai);

#endif
