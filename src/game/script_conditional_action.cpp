#include "precompiled.h"

#include "script_conditional_action.h"

#include "adventure_map.h"
#include "script_context.h"

bool t_script_conditional_action::read_from_map(std::streambuf& stream, int version)
{
	m_condition_ptr = t_abstract_script_boolean_expression::reconstruct_from_map(stream, version);
	if (m_condition_ptr.get() == NULL)
		return false;
	return t_script_branch_action::read_from_map(stream, version);
}

bool t_script_conditional_action::read(std::streambuf& stream, int version)
{
	if (!t_script_branch_action::read(stream, version))
		return false;
	m_condition_ptr = t_abstract_script_boolean_expression::reconstruct(stream, version);
	return m_condition_ptr.get() != NULL;
}

bool t_script_conditional_action::write(std::streambuf& stream) const
{
	if (!t_script_branch_action::write(stream))
		return false;
	return m_condition_ptr->write(stream);
}

bool t_script_conditional_action::choose_branch(t_script_context_hero const& context) const
{
	return get_condition().evaluate(context);
}

bool t_script_conditional_action::choose_branch(t_script_context_town const& context) const
{
	return get_condition().evaluate(context);
}

bool t_script_conditional_action::choose_branch(t_script_context_object const& context) const
{
	return get_condition().evaluate(context);
}

bool t_script_conditional_action::choose_branch(t_script_context_army const& context) const
{
	return get_condition().evaluate(context);
}

bool t_script_conditional_action::choose_branch(t_script_context_global const& context) const
{
	return get_condition().evaluate(context);
}
