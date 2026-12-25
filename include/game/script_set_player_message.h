// The actions that set a text for one player.
//
// The game keeps the two that set a message, which do nothing.
#ifndef SCRIPT_SET_PLAYER_MESSAGE_H
#define SCRIPT_SET_PLAYER_MESSAGE_H

#include <string>

#include "script_player_action.h"

class t_script_set_player_message : public t_script_player_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	std::string const& get_text() const
	{
		return m_text;
	}

private:
	std::string m_text;
}; // SIZE(t_script_set_player_message, 0x1c)

class t_script_set_loss_condition_text : public t_script_set_player_message
{
protected:
	virtual void do_action(t_adventure_map* map, t_player* player,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_set_loss_condition_text, 0x1c)

class t_script_set_win_condition_text : public t_script_set_player_message
{
protected:
	virtual void do_action(t_adventure_map* map, t_player* player,
	                       t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_set_win_condition_text, 0x1c)

template <>
class t_script_action<k_script_set_loss_condition_text>
	: public t_script_action_base<k_script_set_loss_condition_text, t_script_set_loss_condition_text>
{
};

template <>
class t_script_action<k_script_set_loss_message> : public t_script_action_base<k_script_set_loss_message, t_script_set_player_message>
{
};

template <>
class t_script_action<k_script_set_victory_condition_text>
	: public t_script_action_base<k_script_set_victory_condition_text, t_script_set_win_condition_text>
{
};

template <>
class t_script_action<k_script_set_victory_message> : public t_script_action_base<k_script_set_victory_message, t_script_set_player_message>
{
};

#endif
