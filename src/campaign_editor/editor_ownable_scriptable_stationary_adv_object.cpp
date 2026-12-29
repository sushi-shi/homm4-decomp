#include "precompiled.h"

#include "editor_ownable_scriptable_stationary_adv_object.h"

#include "streambuf_operators.h"
#include "string_import_export.h"

// The events came with version 1.
t_editor_ownable_scriptable_stationary_adv_object::t_state::t_state(std::streambuf& stream, i32 version)
{
	if (version < 1)
		return;
	try
	{
		i32 count = get<u16>(stream);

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

void t_editor_ownable_scriptable_stationary_adv_object::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	t_script_context                           context = get_script_context();
	t_triggerable_event_vector::const_iterator const end = m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_triggerable_events.begin(); event != end; ++event)
		client.receive(event->get_script(), context);
}

void t_editor_ownable_scriptable_stationary_adv_object::enumerate_triggerable_event_names(
	t_editor_triggerable_event_name_enumeration_client& client) const
{
	t_triggerable_event_vector::const_iterator const end = m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_triggerable_events.begin(); event != end; ++event)
		client.receive(event->get_name());
}

void t_editor_ownable_scriptable_stationary_adv_object::export_text(std::ostream& stream) const
{
	t_editor_ownable_stationary_adv_object::export_text(stream);

	t_triggerable_event_vector::const_iterator const end = m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_triggerable_events.begin(); event != end; ++event)
		event->export_text(stream);
}

bool t_editor_ownable_scriptable_stationary_adv_object::has_text() const
{
	if (t_editor_ownable_stationary_adv_object::has_text())
		return true;

	t_triggerable_event_vector::const_iterator const end = m_triggerable_events.end();

	for (t_triggerable_event_vector::const_iterator event = m_triggerable_events.begin(); event != end; ++event)
		if (event->has_text())
			return true;
	return false;
}

void t_editor_ownable_scriptable_stationary_adv_object::import_text(std::istream& stream)
{
	try
	{
		t_editor_ownable_stationary_adv_object::import_text(stream);

		t_triggerable_event_vector::iterator const end = m_triggerable_events.end();

		for (t_triggerable_event_vector::iterator event = m_triggerable_events.begin(); event != end; ++event)
			event->import_text(stream);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_ownable_scriptable_stationary_adv_object,
										t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

bool t_editor_ownable_scriptable_stationary_adv_object::write_state(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, m_triggerable_events.size());

		t_triggerable_event_vector::const_iterator const end = m_triggerable_events.end();

		for (t_triggerable_event_vector::const_iterator event = m_triggerable_events.begin(); event != end; ++event)
			if (!event->write(stream))
				return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_script_context t_editor_ownable_scriptable_stationary_adv_object::get_script_context() const
{
	return k_script_context_owned_object;
}
