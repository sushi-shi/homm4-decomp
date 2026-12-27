#include "stdafx.h"

#include "editor_ownable_scriptable_stationary_adv_object.h"

#include "streambuf_operators.h"
#include "string_import_export.h"

// The events came with version 1.
VA(0x00581750, 0x1e6)
t_editor_ownable_scriptable_stationary_adv_object::t_state::t_state(std::streambuf& stream, int version)
{
	if (version < 1)
		return;
	try
	{
		int count = get<unsigned short>(stream);

		m_triggerable_events.reserve(count);
		for (; count > 0; --count)
			m_triggerable_events.push_back(t_editor_ownable_triggerable_event(stream));
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
	catch (t_editor_script_event::t_read_failure const&)
	{
		throw t_read_failure();
	}
}

VA(0x00581960, 0x3a)
void t_editor_ownable_scriptable_stationary_adv_object::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	t_script_context                                 context = get_script_context();
	t_triggerable_event_vector::const_iterator const end = m_state.m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_state.m_triggerable_events.begin(); event != end; ++event)
		client.receive(event->get_script(), context);
}

VA(0x005819a0, 0x2d)
void t_editor_ownable_scriptable_stationary_adv_object::enumerate_triggerable_event_names(
	t_editor_triggerable_event_name_enumeration_client& client) const
{
	t_triggerable_event_vector::const_iterator const end = m_state.m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_state.m_triggerable_events.begin(); event != end; ++event)
		client.receive(event->get_name());
}

VA(0x005819d0, 0x2e)
void t_editor_ownable_scriptable_stationary_adv_object::export_text(std::ostream& stream) const
{
	t_editor_ownable_stationary_adv_object::export_text(stream);

	t_triggerable_event_vector::const_iterator const end = m_state.m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_state.m_triggerable_events.begin(); event != end; ++event)
		event->export_text(stream);
}

VA(0x00581a00, 0x33)
bool t_editor_ownable_scriptable_stationary_adv_object::has_text() const
{
	if (t_editor_ownable_stationary_adv_object::has_text())
		return true;

	t_triggerable_event_vector::const_iterator const end = m_state.m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_state.m_triggerable_events.begin(); event != end; ++event)
		if (event->has_text())
			return true;
	return false;
}

VA(0x00581a40, 0xc4)
void t_editor_ownable_scriptable_stationary_adv_object::import_text(std::istream& stream)
{
	try
	{
		t_editor_ownable_stationary_adv_object::import_text(stream);

		t_triggerable_event_vector::iterator const end = m_state.m_triggerable_events.end();

		for (t_triggerable_event_vector::iterator event = m_state.m_triggerable_events.begin(); event != end; ++event)
			event->import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_ownable_scriptable_stationary_adv_object,
										t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

VA(0x00581b10, 0xca)
bool t_editor_ownable_scriptable_stationary_adv_object::write_state(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, m_state.m_triggerable_events.size());

		t_triggerable_event_vector::const_iterator const end = m_state.m_triggerable_events.end();

		for (t_triggerable_event_vector::const_iterator event = m_state.m_triggerable_events.begin(); event != end; ++event)
			if (!event->write(stream))
				return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00581be0, 0x6)
t_script_context t_editor_ownable_scriptable_stationary_adv_object::get_script_context() const
{
	return k_script_context_owned_object;
}
