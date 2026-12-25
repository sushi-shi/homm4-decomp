// An action for one player, which its target chooses.
//
// The game keeps four actions of this class that do nothing.
#ifndef SCRIPT_PLAYER_ACTION_H
#define SCRIPT_PLAYER_ACTION_H

#include "script_context.h"
#include "script_targeted_action.h"

class t_script_player_action : public t_script_targeted_action<t_script_player_target>
{
protected:
	virtual void do_action(t_adventure_map* map, t_player* player,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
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
}; // SIZE(t_script_player_action, 0xc)

template <>
class t_script_action<k_script_clear_loss_condition_text>
	: public t_script_action_base<k_script_clear_loss_condition_text, t_script_player_action>
{
};

template <>
class t_script_action<k_script_clear_loss_message> : public t_script_action_base<k_script_clear_loss_message, t_script_player_action>
{
};

template <>
class t_script_action<k_script_clear_victory_condition_text>
	: public t_script_action_base<k_script_clear_victory_condition_text, t_script_player_action>
{
};

template <>
class t_script_action<k_script_clear_victory_message> : public t_script_action_base<k_script_clear_victory_message, t_script_player_action>
{
};

#endif
