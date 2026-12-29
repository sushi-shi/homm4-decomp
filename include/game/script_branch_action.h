// An action that decides on something and then executes one of two other actions.
#ifndef SCRIPT_BRANCH_ACTION_H
#define SCRIPT_BRANCH_ACTION_H

#include "abstract_script_action.h"

class t_script_branch_action : public t_abstract_script_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_abstract_script_action const& get_false_subaction() const
	{
		assert(m_false_subaction_ptr.get() != NULL);
		return *m_false_subaction_ptr;
	}
	t_abstract_script_action const& get_true_subaction() const
	{
		assert(m_true_subaction_ptr.get() != NULL);
		return *m_true_subaction_ptr;
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual bool choose_branch(t_script_context_hero const& context) const = 0;
	virtual bool choose_branch(t_script_context_town const& context) const = 0;
	virtual bool choose_branch(t_script_context_object const& context) const = 0;
	virtual bool choose_branch(t_script_context_army const& context) const = 0;
	virtual bool choose_branch(t_script_context_global const& context) const = 0;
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
	virtual void finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	t_counted_ptr<t_abstract_script_action> m_true_subaction_ptr;
	t_counted_ptr<t_abstract_script_action> m_false_subaction_ptr;
}; // SIZE(t_script_branch_action, 0x10)

#endif
