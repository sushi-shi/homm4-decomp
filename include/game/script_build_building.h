// The action that builds a building in a town.
#ifndef SCRIPT_BUILD_BUILDING_H
#define SCRIPT_BUILD_BUILDING_H

#include "abstract_script_action.h"
#include "script_context.h"
#include "town.h"

class t_script_build_building : public t_abstract_script_action
{
public:
	t_script_build_building()
		: m_building(t_town_building())
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_town_building get_building() const
	{
		return m_building;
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
	t_town_building m_building;
}; // SIZE(t_script_build_building, 0xc)

template <>
class t_script_action<k_script_build_building> : public t_script_action_base<k_script_build_building, t_script_build_building>
{
};

#endif
