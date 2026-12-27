#include "stdafx.h"

#include "editor_garrisoned_adv_object.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "editor_event_lists.h"
#include "editor_script_enumeration_client.h"
#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_version = 1;

	t_editor_adv_object_type_registration<t_editor_garrisoned_adv_object> const k_registration(k_adv_object_abandoned_mine);

	t_script_context const k_built_in_event_context[t_editor_garrisoned_adv_object::k_garrison_scriptable_event_count] =
	{
		k_script_context_garrison_and_enemy,
		k_script_context_garrison_and_enemy,
		k_script_context_garrison_and_enemy,
		k_script_context_garrison_and_visitor
	};
}

template <class t_iterator>
static void enumerate_scripts(t_editor_script_action_enumeration_client& client, t_iterator event, t_iterator const end,
                              t_script_context context)
{
	for (; event != end; ++event)
		client.receive(event->get_script(), context);
}

VA(0x00577730, 0x8)
t_script_context t_editor_garrisoned_adv_object::get_script_context(int event)
{
	return k_built_in_event_context[event];
}

VA(0x00577740, 0x24)
void t_editor_garrisoned_adv_object::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x00577770, 0x24)
void t_editor_garrisoned_adv_object::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005777a0, 0x172)
std::auto_ptr<t_abstract_adv_object> t_editor_garrisoned_adv_object::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_garrisoned_adv_object(*this));
}

VA(0x00577920, 0x12)
void t_editor_garrisoned_adv_object::enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const
{
	::enumerate_hero_names(*m_garrison, client);
}

VA(0x00577940, 0xe0)
void t_editor_garrisoned_adv_object::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	for (int event = 0; event < k_garrison_scriptable_event_count; ++event)
		client.receive(m_built_in_events->at(event).get_script(), get_script_context(event));
	enumerate_scripts(client, m_continuous_events->begin(), m_continuous_events->end(), k_script_context_garrison);
	enumerate_scripts(client, m_timed_events->begin(), m_timed_events->end(), k_script_context_garrison);
	enumerate_scripts(client, m_triggerable_events->begin(), m_triggerable_events->end(), k_script_context_garrison);
	::enumerate_script_actions(*m_garrison, client);
}

VA(0x00577a20, 0x47)
void t_editor_garrisoned_adv_object::enumerate_triggerable_event_names(
	t_editor_triggerable_event_name_enumeration_client& client) const
{
	t_triggerable_event_vector::const_iterator const end = m_triggerable_events->end();

	for (t_triggerable_event_vector::const_iterator event = m_triggerable_events->begin(); event != end; ++event)
		client.receive(event->get_name());
	::enumerate_triggerable_event_names(*m_garrison, client);
}

// Retail bug: the names and the biographies of the heroes in the garrison are left out, here and in
// the next two functions, so they cannot be translated.
VA(0x00577a70, 0x95)
void t_editor_garrisoned_adv_object::export_text(std::ostream& stream) const
{
	t_editor_stationary_adv_object::export_text(stream);
	export_events(stream, *m_built_in_events);
	export_events(stream, *m_continuous_events);
	export_events(stream, *m_timed_events);
	export_events(stream, *m_triggerable_events);
}

VA(0x00577b10, 0xab)
bool t_editor_garrisoned_adv_object::has_text() const
{
	return t_editor_stationary_adv_object::has_text() || have_text(*m_built_in_events) || have_text(*m_continuous_events)
	    || have_text(*m_timed_events) || have_text(*m_triggerable_events);
}

VA(0x00577bc0, 0x170)
void t_editor_garrisoned_adv_object::import_text(std::istream& stream)
{
	try
	{
		t_editor_stationary_adv_object::import_text(stream);
		import_events(stream, *m_built_in_events);
		import_events(stream, *m_continuous_events);
		import_events(stream, *m_timed_events);
		import_events(stream, *m_triggerable_events);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<
			t_editor_garrisoned_adv_object, t_typed_import_text_error<t_editor_adv_object, t_import_text_error> >();
	}
}

VA(0x00577ea0, 0x183)
bool t_editor_garrisoned_adv_object::read(std::streambuf& stream)
{
	unsigned short version = get<unsigned short>(stream);

	return read(stream, version);
}

bool t_editor_garrisoned_adv_object::read_built_in_events(std::streambuf& stream, unsigned short version)
{
	t_built_in_event_vector::iterator const end = m_built_in_events->end();

	for (t_built_in_event_vector::iterator event = m_built_in_events->begin(); event != end; ++event)
		if (!event->read(stream))
			return false;
	return true;
}

VA(0x00578030, 0x20f)
bool t_editor_garrisoned_adv_object::read_continuous_events(std::streambuf& stream, unsigned short version)
{
	unsigned short count = get<unsigned short>(stream);

	m_continuous_events->clear();
	m_continuous_events->reserve(count);
	for (; count != 0; --count)
		m_continuous_events->push_back(t_editor_ownable_continuous_event(stream));
	return true;
}

bool t_editor_garrisoned_adv_object::read_garrison(std::streambuf& stream, unsigned short version)
{
	m_garrison.reset();
	m_has_garrison = get<unsigned char>(stream) != 0;
	return !m_has_garrison || m_garrison->read(stream);
}

VA(0x00578240, 0x268)
bool t_editor_garrisoned_adv_object::read_timed_events(std::streambuf& stream, unsigned short version)
{
	unsigned short count = get<unsigned short>(stream);

	m_timed_events->clear();
	m_timed_events->reserve(count);
	for (; count != 0; --count)
		m_timed_events->push_back(t_editor_ownable_timed_event(stream));
	return true;
}

VA(0x005784b0, 0x252)
bool t_editor_garrisoned_adv_object::read_triggerable_events(std::streambuf& stream, unsigned short version)
{
	unsigned short count = get<unsigned short>(stream);

	m_triggerable_events->clear();
	m_triggerable_events->reserve(count);
	for (; count != 0; --count)
		m_triggerable_events->push_back(t_editor_ownable_triggerable_event(stream));
	return true;
}

VA(0x00578710, 0x162)
bool t_editor_garrisoned_adv_object::read(std::streambuf& stream, unsigned short version)
{
	if (version > k_version)
		return false;
	if (version == 0)
		return true;
	return read_built_in_events(stream, version) && read_continuous_events(stream, version) && read_timed_events(stream, version)
	    && read_triggerable_events(stream, version) && read_garrison(stream, version);
}

VA(0x00578880, 0x22d)
bool t_editor_garrisoned_adv_object::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	return write_data(stream);
}

bool t_editor_garrisoned_adv_object::write_built_in_events(std::streambuf& stream) const
{
	t_built_in_event_vector::const_iterator const end = m_built_in_events->end();

	for (t_built_in_event_vector::const_iterator event = m_built_in_events->begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

bool t_editor_garrisoned_adv_object::write_continuous_events(std::streambuf& stream) const
{
	put<unsigned short>(stream, m_continuous_events->size());

	t_continuous_event_vector::const_iterator const end = m_continuous_events->end();

	for (t_continuous_event_vector::const_iterator event = m_continuous_events->begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

bool t_editor_garrisoned_adv_object::write_timed_events(std::streambuf& stream) const
{
	put<unsigned short>(stream, m_timed_events->size());

	t_timed_event_vector::const_iterator const end = m_timed_events->end();

	for (t_timed_event_vector::const_iterator event = m_timed_events->begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

bool t_editor_garrisoned_adv_object::write_triggerable_events(std::streambuf& stream) const
{
	put<unsigned short>(stream, m_triggerable_events->size());

	t_triggerable_event_vector::const_iterator const end = m_triggerable_events->end();

	for (t_triggerable_event_vector::const_iterator event = m_triggerable_events->begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

VA(0x00578ab0, 0x1fa)
bool t_editor_garrisoned_adv_object::write_data(std::streambuf& stream) const
{
	return write_built_in_events(stream) && write_continuous_events(stream) && write_timed_events(stream)
	    && write_triggerable_events(stream) && write_garrison(stream);
}

bool t_editor_garrisoned_adv_object::write_garrison(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_has_garrison);
	if (m_has_garrison)
		return m_garrison->write(stream);
	return true;
}
