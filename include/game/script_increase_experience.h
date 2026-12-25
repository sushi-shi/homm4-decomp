// The actions that give a hero experience, by points or by whole levels.
#ifndef SCRIPT_INCREASE_EXPERIENCE_H
#define SCRIPT_INCREASE_EXPERIENCE_H

#include "script_hero_adjustment_action.h"

class t_script_increase_experience : public t_script_hero_adjustment_action<unsigned long>
{
protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void execute(t_script_context_hero const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_town const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_army const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	virtual void make_adjustment(t_adventure_map* map, t_hero* hero,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_increase_experience, 0x10)

class t_script_increase_experience_level : public t_script_hero_adjustment_action<unsigned char>
{
protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void execute(t_script_context_hero const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_town const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_army const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	virtual void make_adjustment(t_adventure_map* map, t_hero* hero,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_increase_experience_level, 0x10)

template <>
class t_script_action<k_script_increase_experience>
	: public t_script_action_base<k_script_increase_experience, t_script_increase_experience>
{
};

template <>
class t_script_action<k_script_increase_experience_level>
	: public t_script_action_base<k_script_increase_experience_level, t_script_increase_experience_level>
{
};

#endif
