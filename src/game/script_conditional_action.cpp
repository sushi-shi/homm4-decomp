#include "precompiled.h"

#include "script_conditional_action.h"

#include "adventure_map.h"
#include "script_context.h"
#include "va.h"

// Evidence: Complete sets up k_tile_size here (0x008248b0), so the unit reads adventure_map.h. The
// numbers of the debug build do without it.

VA(0x008248d0, 0xac)
bool t_script_conditional_action::read_from_map(std::streambuf& stream, int version)
{
	m_condition_ptr = t_abstract_script_boolean_expression::reconstruct_from_map(stream, version);
	if (m_condition_ptr.get() == 0)
		return false;
	return t_script_branch_action::read_from_map(stream, version);
}

VA(0x00824980, 0xbf)
bool t_script_conditional_action::read(std::streambuf& stream, int version)
{
	if (!t_script_branch_action::read(stream, version))
		return false;
	m_condition_ptr = t_abstract_script_boolean_expression::reconstruct(stream, version);
	return m_condition_ptr.get() != 0;
}

VA(0x00824a40, 0x25)
bool t_script_conditional_action::write(std::streambuf& stream) const
{
	if (!t_script_branch_action::write(stream))
		return false;
	return m_condition_ptr->write(stream);
}

VA(0x00824a70, 0x51)
bool t_script_conditional_action::choose_branch(t_script_context_hero const& context) const
{
	return get_condition().evaluate(context);
}

VA(0x00824ad0, 0x5f)
bool t_script_conditional_action::choose_branch(t_script_context_town const& context) const
{
	return get_condition().evaluate(context);
}

VA(0x00824b30, 0x27)
bool t_script_conditional_action::choose_branch(t_script_context_object const& context) const
{
	return get_condition().evaluate(context);
}

VA(0x00824b60, 0x5b)
bool t_script_conditional_action::choose_branch(t_script_context_army const& context) const
{
	return get_condition().evaluate(context);
}

VA(0x00824bc0, 0x1a)
bool t_script_conditional_action::choose_branch(t_script_context_global const& context) const
{
	return get_condition().evaluate(context);
}
