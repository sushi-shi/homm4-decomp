// An action that changes a number of one army, which its target chooses.
#ifndef SCRIPT_ARMY_ADJUSTMENT_ACTION_H
#define SCRIPT_ARMY_ADJUSTMENT_ACTION_H

#include "script_context.h"
#include "script_simple_adjustment.h"
#include "script_targeting.h"

template <class t_number>
class t_script_army_adjustment_action : public t_script_simple_adjustment_action<t_script_army_target, t_number>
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
	virtual void do_action(t_creature_array*                                 army,
                        t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
};

template <class t_number>
inline void t_script_army_adjustment_action<t_number>::execute(
	t_script_context_hero const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_creature_array* army = select_army_by_target(this->get_target(), NULL, context.army, context.other_army);

	do_action(army, execution);
}

template <class t_number>
inline void t_script_army_adjustment_action<t_number>::execute(
	t_script_context_town const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_creature_array* army = select_army_by_target(this->get_target(), context.army, NULL, context.other_army);

	do_action(army, execution);
}

template <class t_number>
inline void t_script_army_adjustment_action<t_number>::execute(
	t_script_context_object const&                    context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

template <class t_number>
inline void t_script_army_adjustment_action<t_number>::execute(
	t_script_context_army const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_creature_array* army = select_army_by_target(this->get_target(), NULL, context.army, context.other_army);

	do_action(army, execution);
}

template <class t_number>
inline void t_script_army_adjustment_action<t_number>::execute(
	t_script_context_global const&                    context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

#endif
