// An action that changes a number of one hero, which its target chooses.
#ifndef SCRIPT_HERO_ADJUSTMENT_ACTION_H
#define SCRIPT_HERO_ADJUSTMENT_ACTION_H

#include "script_context.h"
#include "script_simple_adjustment.h"
#include "script_targeting.h"

template <class t_number>
class t_script_hero_adjustment_action : public t_script_simple_adjustment_action<t_script_hero_target, t_number>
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
	virtual void make_adjustment(t_adventure_map* map, t_hero* hero,
                              t_counted_ptr<t_script_action_execution_context>& execution) const = 0;
};

template <class t_number>
inline void t_script_hero_adjustment_action<t_number>::execute(
	t_script_context_hero const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_hero* hero = select_hero_by_target(this->get_target(), NULL, context.hero, context.army, context.other_army);

	make_adjustment(context.adventure_map, hero, execution);
}

// The other army stands for the army too, also where the town has no garrison; there
// t_script_hero_action finds no hero for the target "army".
template <class t_number>
inline void t_script_hero_adjustment_action<t_number>::execute(
	t_script_context_town const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_hero* hero = select_hero_by_target(this->get_target(), context.army, NULL, context.other_army, context.other_army);

	make_adjustment(context.adventure_map, hero, execution);
}

template <class t_number>
inline void t_script_hero_adjustment_action<t_number>::execute(
	t_script_context_object const&                    context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

template <class t_number>
inline void t_script_hero_adjustment_action<t_number>::execute(
	t_script_context_army const&                      context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_hero* hero = select_hero_by_target(this->get_target(), NULL, NULL, context.army, context.other_army);

	make_adjustment(context.adventure_map, hero, execution);
}

template <class t_number>
inline void t_script_hero_adjustment_action<t_number>::execute(
	t_script_context_global const&                    context,
	t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(false);
}

#endif
