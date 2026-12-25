// The actions that end the game for a player, and those that switch the usual
// way to win off and on.
#ifndef SCRIPT_VICTORY_H
#define SCRIPT_VICTORY_H

#include "script_player_action.h"

class t_script_win_game : public t_script_player_action
{
protected:
	virtual void do_action(t_adventure_map* map, t_player* player,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_win_game, 0xc)

class t_script_lose_game : public t_script_player_action
{
protected:
	virtual void do_action(t_adventure_map* map, t_player* player,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_lose_game, 0xc)

class t_script_action_disable_std_victory_condition : public t_script_player_action
{
protected:
	virtual void do_action(t_adventure_map* map, t_player* player,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_action_disable_std_victory_condition, 0xc)

class t_script_action_enable_std_victory_condition : public t_script_player_action
{
protected:
	virtual void do_action(t_adventure_map* map, t_player* player,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_action_enable_std_victory_condition, 0xc)

template <>
class t_script_action<k_script_win_game> : public t_script_action_base<k_script_win_game, t_script_win_game>
{
};

template <>
class t_script_action<k_script_lose_game> : public t_script_action_base<k_script_lose_game, t_script_lose_game>
{
};

template <>
class t_script_action<k_script_disable_std_victory_condition> : public t_script_action_base<k_script_disable_std_victory_condition, t_script_action_disable_std_victory_condition>
{
};

template <>
class t_script_action<k_script_enable_std_victory_condition> : public t_script_action_base<k_script_enable_std_victory_condition, t_script_action_enable_std_victory_condition>
{
};

#endif
