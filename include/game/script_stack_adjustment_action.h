// An action that changes a number of one hero or of all stacks of an army, which
// its target chooses.
#ifndef SCRIPT_STACK_ADJUSTMENT_ACTION_H
#define SCRIPT_STACK_ADJUSTMENT_ACTION_H

#include "hero.h"
#include "script_context.h"
#include "script_simple_adjustment.h"
#include "script_targeting.h"

template <class t_number>
class t_script_stack_adjustment_action : public t_script_simple_adjustment_action<t_script_stack_target, t_number>
{
protected:
	virtual void execute(t_script_context_hero const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_town const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_object const&                    context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_army const&                      context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void execute(t_script_context_global const&                    context,
                      t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void make_adjustment(t_creature_stack*                                 stack,
                              t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
	virtual void make_adjustment(t_creature_array*                                 army,
                              t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
};

template <class t_number>
inline void t_script_stack_adjustment_action<t_number>::execute(
	t_script_context_hero const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (this->get_target() == k_script_stack_target_this)
	{
		make_adjustment(context.hero, execution);
		return;
	}

	t_creature_array* army = select_creature_array_by_target(this->get_target(), NULL, context.army, context.other_army);

	make_adjustment(army, execution);
}

template <class t_number>
inline void t_script_stack_adjustment_action<t_number>::execute(
	t_script_context_town const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_creature_array* army = select_creature_array_by_target(this->get_target(), context.army, NULL, context.other_army);

	make_adjustment(army, execution);
}

template <class t_number>
inline void t_script_stack_adjustment_action<t_number>::execute(
	t_script_context_object const&                    context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

template <class t_number>
inline void t_script_stack_adjustment_action<t_number>::execute(
	t_script_context_army const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_creature_array* army = select_creature_array_by_target(this->get_target(), NULL, context.army, context.other_army);

	make_adjustment(army, execution);
}

template <class t_number>
inline void t_script_stack_adjustment_action<t_number>::execute(
	t_script_context_global const&                    context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

#endif
