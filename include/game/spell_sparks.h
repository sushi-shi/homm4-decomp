// The sparks that fly from the caster into three directions.
#ifndef SPELL_SPARKS_H
#define SPELL_SPARKS_H

#include "combat_creature_list.h"
#include "combat_spell.h"
#include "direction.h"
#include "map_point_2d.h"

// The creatures that sparks of this creature hit when it looks into the direction.
t_combat_creature_list get_sparks_targets(t_combat_creature* creature, t_direction direction);

class t_spell_sparks : public t_combat_spell
{
public:
	t_spell_sparks(t_battlefield& battlefield, t_spell spell);

	virtual bool            begin_casting();
	virtual void            begin_remote_casting(std::list<t_combat_target> const& targets);
	virtual bool            cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
	                                bool mirrored);
	virtual void            execute(t_combat_creature& target);
	virtual void            execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double          get_cancel_weight(t_combat_creature const& target) const;
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);
	virtual int             get_value(t_combat_creature* target) const;

	void set_destination(t_map_point_2d const& position)
	{
		m_destination = position;
	}
	void set_target(t_counted_ptr<t_combat_creature> target)
	{
		m_target = target;
	}

protected:
	void begin_attack(t_combat_creature& creature);
	void cast(t_counted_ptr<t_combat_creature> caster, t_direction direction, int power, t_combat_creature_list const& targets,
	          bool mirrored);
	void move_to_attack(t_map_point_2d const& position);

	t_map_point_2d                   m_destination; // where the caster goes first
	t_counted_ptr<t_combat_creature> m_target;      // the creature that the caster turns to
};

#endif
