// The spell that burns everything around its target.
#ifndef FIRE_RING_H
#define FIRE_RING_H

#include <string>

#include "combat_creature_list.h"
#include "combat_spell.h"
#include "combat_target.h"
#include "counted_ptr.h"
#include "map_point_2d.h"

class t_battlefield;
class t_combat_creature;

class t_fire_ring : public t_combat_spell
{
public:
	t_fire_ring(t_battlefield& battlefield, t_spell spell);

	virtual double          ai_weight(t_combat_creature const& target) const;
	virtual bool            begin_casting();
	virtual void            begin_remote_casting(t_combat_target_list const& targets);
	virtual bool            can_cast(t_screen_point const& point) const;
	virtual bool            cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                                bool mirrored);
	virtual void            execute(t_combat_creature& target);
	virtual void            execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double          get_cancel_weight(t_combat_creature const& target) const;
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

	static void get_basic_target_list(t_battlefield& battlefield, t_map_point_2d const& cell, t_combat_creature_list& targets);
	static void get_basic_target_list(t_battlefield& battlefield, t_combat_creature const* center,
	                                  t_combat_creature_list& targets);

protected:
	static void get_basic_target_list(t_battlefield& battlefield, t_map_point_2d const& position, t_combat_creature const* center,
	                                  int size, t_combat_creature_list& targets);

	bool                   can_cast(t_screen_point const& point, t_counted_ptr<t_combat_creature>& creature, t_map_point_2d& cell,
	                                t_combat_creature_list& targets, std::string* help_text) const;
	t_combat_creature_list get_targets(t_map_point_2d const& position, t_combat_creature* center, int size) const;
	t_combat_creature_list get_targets(t_combat_creature* center) const;
	t_combat_creature_list get_targets(t_map_point_2d const& cell) const;

	t_map_point_2d                   m_cell;
	t_counted_ptr<t_combat_creature> m_creature; // in the middle, 0 if the spell is cast on a cell
	t_combat_creature_list           m_targets;
};

#endif
