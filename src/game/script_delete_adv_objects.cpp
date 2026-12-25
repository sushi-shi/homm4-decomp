#include "precompiled.h"

#include "script_delete_adv_objects.h"

#include "adventure_map.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x00826690, 0x14)
bool t_script_delete_adv_objects::read_from_map(std::streambuf& stream, int version)
{
	return read_string16(stream, m_marker_name);
}

bool t_script_delete_adv_objects::read(std::streambuf& stream, int version)
{
	return read_string16(stream, m_marker_name);
}

// Retail bug: a failure to write the name is not reported.
VA(0x008266b0, 0x56)
bool t_script_delete_adv_objects::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;
	write_string16(stream, m_marker_name);
	return true;
}

VA(0x00826710, 0x13)
void t_script_delete_adv_objects::execute(t_script_context_hero const& context,
                                          t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(context.adventure_map != 0);
	context.adventure_map->remove_by_deletion_marker(get_marker_name());
}

VA(0x00826730, 0x13)
void t_script_delete_adv_objects::execute(t_script_context_town const& context,
                                          t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(context.adventure_map != 0);
	context.adventure_map->remove_by_deletion_marker(get_marker_name());
}

void t_script_delete_adv_objects::execute(t_script_context_object const& context,
                                          t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(context.adventure_map != 0);
	context.adventure_map->remove_by_deletion_marker(get_marker_name());
}

VA(0x00826750, 0x13)
void t_script_delete_adv_objects::execute(t_script_context_army const& context,
                                          t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(context.adventure_map != 0);
	context.adventure_map->remove_by_deletion_marker(get_marker_name());
}

VA(0x00826770, 0x12)
void t_script_delete_adv_objects::execute(t_script_context_global const& context,
                                          t_counted_ptr<t_script_action_execution_context>& execution) const
{
	assert(context.adventure_map != 0);
	context.adventure_map->remove_by_deletion_marker(get_marker_name());
}
