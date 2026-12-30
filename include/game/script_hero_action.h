// An action for one hero, which its target chooses.
#ifndef SCRIPT_HERO_ACTION_H
#define SCRIPT_HERO_ACTION_H

#include "script_context.h"
#include "script_targeted_action.h"
#include "script_targeting.h"

class t_script_hero_action : public t_script_targeted_action<t_script_hero_target>
{
protected:
	virtual void do_action(t_hero* hero, t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void execute(t_script_context_hero const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		t_hero* hero = select_hero_by_target(get_target(), NULL, context.hero, context.army, context.other_army);

		do_action(hero, execution);
	}
	virtual void execute(t_script_context_town const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		t_hero* hero = select_hero_by_target(get_target(), context.army, NULL, NULL, context.other_army);

		do_action(hero, execution);
	}
	virtual void execute(t_script_context_object const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		assert(false);
	}
	virtual void execute(t_script_context_army const&                      context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		t_hero* hero = select_hero_by_target(get_target(), NULL, NULL, context.army, context.other_army);

		do_action(hero, execution);
	}
	virtual void execute(t_script_context_global const&                    context,
	                     t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		assert(false);
	}
}; // SIZE(t_script_hero_action, 0xc)

#endif
