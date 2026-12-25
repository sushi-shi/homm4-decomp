// The action that gives an object, a town or an army to another player.
#ifndef SCRIPT_CHANGE_OWNER_H
#define SCRIPT_CHANGE_OWNER_H

#include "abstract_script_action.h"
#include "player_color.h"
#include "script_context.h"

class t_script_change_owner : public t_abstract_script_action
{
public:
	t_script_change_owner()
		: m_owner_color(k_player_gray)
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_player_color get_owner_color() const
	{
		return m_owner_color;
	}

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

private:
	t_player_color m_owner_color;
}; // SIZE(t_script_change_owner, 0xc)

template <>
class t_script_action<k_script_change_owner> : public t_script_action_base<k_script_change_owner, t_script_change_owner>
{
};

#endif
