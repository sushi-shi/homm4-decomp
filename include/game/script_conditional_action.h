// The action "if": a condition chooses one of two actions.
#ifndef SCRIPT_CONDITIONAL_ACTION_H
#define SCRIPT_CONDITIONAL_ACTION_H

#include "abstract_script_expression.h"
#include "script_branch_action.h"

class t_script_conditional_action : public t_script_branch_action
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_abstract_script_boolean_expression const& get_condition() const
	{
		assert(m_condition_ptr.get() != 0);
		return *m_condition_ptr;
	}

protected:
	virtual bool choose_branch(t_script_context_hero const& context) const;
	virtual bool choose_branch(t_script_context_town const& context) const;
	virtual bool choose_branch(t_script_context_object const& context) const;
	virtual bool choose_branch(t_script_context_army const& context) const;
	virtual bool choose_branch(t_script_context_global const& context) const;

private:
	t_counted_ptr<t_abstract_script_boolean_expression> m_condition_ptr;
}; // SIZE(t_script_conditional_action, 0x14)

template <>
class t_script_action<k_script_conditional_action> : public t_script_action_base<k_script_conditional_action, t_script_conditional_action>
{
};

#endif
