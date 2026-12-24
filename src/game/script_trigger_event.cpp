#include "precompiled.h"

#include "script_trigger_event.h"

#include "adventure_map.h"
#include "adventure_map_window.h"
#include "streambuf_operators.h"
#include "va.h"

bool t_script_trigger_event::read_from_map(std::streambuf& stream, int version)
{
	return read_string16(stream, m_event_name);
}

bool t_script_trigger_event::read(std::streambuf& stream, int version)
{
	return read_string16(stream, m_event_name);
}

VA(0x00837020, 0x6e)
bool t_script_trigger_event::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;
	return write_string16(stream, m_event_name);
}

VA(0x00837090, 0x28)
void t_script_trigger_event::execute(t_script_context_hero const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	context.adventure_map->process_triggerable_events(get_event_name(),
	                                                  context.adventure_map->get_map_window()->get_frame());
}

VA(0x008370C0, 0x28)
void t_script_trigger_event::execute(t_script_context_town const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	context.adventure_map->process_triggerable_events(get_event_name(),
	                                                  context.adventure_map->get_map_window()->get_frame());
}

VA(0x008370F0, 0x26)
void t_script_trigger_event::execute(t_script_context_object const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	context.adventure_map->process_triggerable_events(get_event_name(),
	                                                  context.adventure_map->get_map_window()->get_frame());
}

VA(0x00837120, 0x28)
void t_script_trigger_event::execute(t_script_context_army const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	context.adventure_map->process_triggerable_events(get_event_name(),
	                                                  context.adventure_map->get_map_window()->get_frame());
}

void t_script_trigger_event::execute(t_script_context_global const& context,
                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	context.adventure_map->process_triggerable_events(get_event_name(),
	                                                  context.adventure_map->get_map_window()->get_frame());
}
