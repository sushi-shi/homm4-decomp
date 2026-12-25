// The actions that give spell points to a hero or take them away.
#ifndef SCRIPT_ADJUST_CUR_SPELL_POINTS_H
#define SCRIPT_ADJUST_CUR_SPELL_POINTS_H

#include "script_hero_adjustment_action.h"

class t_script_decrease_cur_spell_points : public t_script_hero_adjustment_action<unsigned short>
{
protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	virtual void make_adjustment(t_adventure_map* map, t_hero* hero,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_decrease_cur_spell_points, 0x10)

class t_script_increase_cur_spell_points : public t_script_hero_adjustment_action<unsigned short>
{
protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	virtual void make_adjustment(t_adventure_map* map, t_hero* hero,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_increase_cur_spell_points, 0x10)

template <>
class t_script_action<k_script_decrease_cur_spell_points>
	: public t_script_action_base<k_script_decrease_cur_spell_points, t_script_decrease_cur_spell_points>
{
};

template <>
class t_script_action<k_script_increase_cur_spell_points>
	: public t_script_action_base<k_script_increase_cur_spell_points, t_script_increase_cur_spell_points>
{
};

#endif
