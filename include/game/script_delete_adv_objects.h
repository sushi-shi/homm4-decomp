// The action that removes all objects of the map with one marker.
#ifndef SCRIPT_DELETE_ADV_OBJECTS_H
#define SCRIPT_DELETE_ADV_OBJECTS_H

#include <string>

#include "abstract_script_action.h"
#include "script_context.h"

class t_script_delete_adv_objects : public t_abstract_script_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	std::string const& get_marker_name() const
	{
		return m_marker_name;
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
	std::string m_marker_name;
}; // SIZE(t_script_delete_adv_objects, 0x18)

template <>
class t_script_action<k_script_delete_adv_objects> : public t_script_action_base<k_script_delete_adv_objects, t_script_delete_adv_objects>
{
};

#endif
