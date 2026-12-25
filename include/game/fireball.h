// The spells that work on every creature around a cell.
#ifndef FIREBALL_H
#define FIREBALL_H

#include <list>
#include <string>

#include "cached_ptr.h"
#include "combat_creature_list.h"
#include "combat_spell.h"
#include "combat_target.h"
#include "counted_ptr.h"
#include "map_point_2d.h"
#include "missile_type.h"

class t_combat_actor_model;

// A cell that the computer player may choose.
struct t_ai_area_target
{
	t_combat_creature_list creatures;
	double                 value;
	t_map_point_2d         position;
};

class t_ai_area_target_list : public std::list<t_ai_area_target>
{
};

class t_area_spell : public t_combat_spell
{
public:
	t_area_spell(t_battlefield& battlefield, t_spell spell);

	virtual void            ai_cast_spell();
	virtual bool            begin_casting();
	virtual void            begin_remote_casting(t_combat_target_list const& targets);
	virtual bool            can_cast(t_screen_point const& point) const;
	virtual void            execute(t_combat_creature& target);
	virtual void            execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

protected:
	// What the missile takes along.
	struct t_impact_data
	{
		int  power;
		bool mirrored;
	};

	virtual void cast(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, int power, bool mirrored) = 0;
	virtual int  get_radius() const; // in parts of a cell, 16 for each
	virtual void show_impact(t_map_point_2d position, bool mirrored) = 0;

	bool                   can_cast(t_map_point_2d const& position) const;
	void                   evaluate_overlap(t_combat_creature const& first, t_combat_creature const& second,
	                                        t_ai_area_target_list& targets) const;
	void                   evaluate_target(t_map_point_2d const& position, t_ai_area_target_list& targets) const;
	void                   evaluate_targets(t_ai_area_target_list& targets) const;
	bool                   get_map_point(t_screen_point const& point, t_map_point_2d& position) const;
	double                 get_square_value(t_map_point_2d const& position) const;
	t_combat_creature_list get_targets(t_counted_ptr<t_combat_creature> caster, t_map_point_2d const& position) const;
	void                   impact(t_counted_ptr<t_combat_creature> attacker, t_map_point_2d position, t_impact_data data);
	void                   launch(t_missile_type type, t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, int power,
	                              bool mirrored);
	void                   place_spell(t_cached_ptr<t_combat_actor_model> model, t_map_point_2d position, bool mirrored);

	t_map_point_2d m_target;
}; // SIZE(t_area_spell, 0x40)

class t_fireball : public t_area_spell
{
public:
	t_fireball(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual bool   cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual double get_cancel_weight(t_combat_creature const& target) const;

protected:
	virtual void cast(t_counted_ptr<t_combat_creature> caster, t_map_point_2d position, int power, bool mirrored);
	virtual void show_impact(t_map_point_2d position, bool mirrored);

	void place_fireball(t_map_point_2d position, bool mirrored);
}; // SIZE(t_fireball, 0x40)

#endif
