// The action that starts the events of the map with one name.
#ifndef SCRIPT_TRIGGER_EVENT_H
#define SCRIPT_TRIGGER_EVENT_H

#include <string>

#include "abstract_script_action.h"
#include "script_context.h"

class t_script_trigger_event : public t_abstract_script_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	std::string const& get_event_name() const
	{
		return m_event_name;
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
	std::string m_event_name;
}; // SIZE(t_script_trigger_event, 0x18)

template <>
class t_script_action<k_script_trigger_event> : public t_script_action_base<k_script_trigger_event, t_script_trigger_event>
{
};

#endif
