// The actions that give artifacts to a hero or an army, or take them away.
#ifndef SCRIPT_ARTIFACT_ACTION_H
#define SCRIPT_ARTIFACT_ACTION_H

#include "artifact.h"
#include "script_stack_action.h"

class t_script_artifact_action : public t_script_stack_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_artifact_list const& get_artifacts() const
	{
		return m_artifacts;
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	t_artifact_list m_artifacts;
}; // SIZE(t_script_artifact_action, 0x1c)

class t_script_give_artifact : public t_script_artifact_action
{
protected:
	virtual void make_adjustment(t_creature_stack* stack, t_creature_array* army,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void make_adjustment(t_creature_array*                                 army,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_give_artifact, 0x1c)

template <>
class t_script_action<k_script_give_artifacts> : public t_script_action_base<k_script_give_artifacts, t_script_give_artifact>
{
};

class t_script_take_artifact : public t_script_artifact_action
{
protected:
	virtual void make_adjustment(t_creature_stack* stack, t_creature_array* army,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
	virtual void make_adjustment(t_creature_array*                                 army,
	                             t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_take_artifact, 0x1c)

template <>
class t_script_action<k_script_take_artifacts> : public t_script_action_base<k_script_take_artifacts, t_script_take_artifact>
{
};

#endif
