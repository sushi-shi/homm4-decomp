// An action for one hero or for the first of an army that fits, which its target chooses.
#ifndef SCRIPT_STACK_ACTION_H
#define SCRIPT_STACK_ACTION_H

#include "hero.h"
#include "script_context.h"
#include "script_targeted_action.h"
#include "script_targeting.h"

class t_script_stack_action : public t_script_targeted_action<t_script_stack_target>
{
protected:
	virtual void make_adjustment(t_creature_stack* stack, t_creature_array* army,
                              t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void make_adjustment(t_creature_array*                                 army,
                              t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void execute(t_script_context_hero const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		if (get_target() == k_script_stack_target_this)
		{
			make_adjustment(context.hero, context.army, execution);
			return;
		}

		t_creature_array* army = select_creature_array_by_target(get_target(), NULL, context.army, context.other_army);

		make_adjustment(army, execution);
	}
	virtual void execute(t_script_context_town const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		t_creature_array* army = select_creature_array_by_target(get_target(), context.army, NULL, context.other_army);

		make_adjustment(army, execution);
	}
	virtual void execute(t_script_context_object const&                    context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		assert(false);
	}
	virtual void execute(t_script_context_army const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		t_creature_array* army = select_creature_array_by_target(get_target(), NULL, context.army, context.other_army);

		make_adjustment(army, execution);
	}
	virtual void execute(t_script_context_global const&                    context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const
	{
		assert(false);
	}
};

#endif
