// The computer player looks here for the best thing that a creature can do in its turn.
#ifndef COMBAT_AI_H
#define COMBAT_AI_H

#include <list>

#include "fixed_ints.h"
#include "abstract_combat_ai_action.h"
#include "ai_combat_data_cache.h"
#include "counted_ptr.h"

class t_area_effect_point;
class t_battlefield;
class t_combat_creature;

class t_combat_ai
{
public:
	t_combat_ai(t_combat_creature& actor);

	// What it is worth that the damage frees the creatures that the target hinders. With is_melee
	// the target looks in the direction of the angle afterwards and hinders only what stands there,
	// but no caller uses that.
	static double get_zoc_change_weight(i32 damage, t_combat_creature const& target, bool is_melee, i32 angle);
	// Whether the creature, when it looks in the direction of the angle, hinders the target.
	static double would_interfere(t_combat_creature const& creature, t_combat_creature const& target, i32 angle, bool ignore_blindness);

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
	typedef std::list< t_counted_ptr<t_abstract_combat_ai_action> > t_action_list;

	// Whether the first one hits no friend that the second one spares, and no enemy less.
	bool                                       area_effect_point_is_better(t_area_effect_point const& left,
                                                                        t_area_effect_point const& right) const;
	void                                       generate_ranged();
	void                                       generate_spell();
	t_counted_ptr<t_abstract_combat_ai_action> get_best_of_list(t_action_list& list);

	t_combat_creature&                         m_actor;
	t_counted_ptr<t_abstract_combat_ai_action> m_best_action;
};

// Lets the side that has to act retreat or surrender if it is about to lose. A
// human player is asked.
bool ai_check_retreat(t_battlefield& battlefield);
// Asks the player of the other side whether the computer player may surrender.
bool request_surrender(t_battlefield& battlefield, bool defender, bool& was_forced);
bool threatens_enemies(t_combat_creature const& creature);

#endif
