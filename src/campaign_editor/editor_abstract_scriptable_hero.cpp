#include "stdafx.h"

#include "editor_abstract_scriptable_hero.h"

#include "streambuf_operators.h"
#include "string_import_export.h"

// Evidence: LINK folded the equal functions of the armies' and the heroes' events into one each.
// Those without an address here stand with the other of the two. The helpers follow from what the
// compiler copied: with loops in their place it calls other functions.
namespace
{
	typedef t_static_vector<t_editor_ownable_built_in_event, k_hero_scriptable_event_count> t_built_in_events;

	t_script_context const k_built_in_event_context[k_hero_scriptable_event_count] =
	{
		k_script_context_hero_and_enemy,
		k_script_context_hero_and_enemy,
		k_script_context_hero_and_enemy
	};

	template <class t_event>
	bool read_events(std::streambuf& stream, int version, std::vector<t_event>& result)
	{
		int                  count = get<unsigned short>(stream);
		std::vector<t_event> events;

		events.reserve(count);
		try
		{
			for (; count > 0; --count)
				events.push_back(t_event(stream));
		}
		catch (t_editor_script_event::t_read_failure const&)
		{
			return false;
		}
		result.swap(events);
		return true;
	}

	template <class t_events>
	bool write_events(std::streambuf& stream, t_events const& events)
	{
		t_events::const_iterator const end = events.end();

		for (t_events::const_iterator event = events.begin(); event != end; ++event)
			if (!event->write(stream))
				return false;
		return true;
	}

	template <class t_event>
	void enumerate_scripts(t_editor_script_action_enumeration_client& client, std::vector<t_event> const& events,
	                       t_script_context context)
	{
		std::vector<t_event>::const_iterator const end = events.end();

		for (std::vector<t_event>::const_iterator event = events.begin(); event != end; ++event)
			client.receive(event->get_script(), context);
	}

	template <class t_event>
	bool write_vector(std::streambuf& stream, std::vector<t_event> const& events)
	{
		put<unsigned short>(stream, events.size());
		return write_events(stream, events);
	}

	template <class t_events>
	void export_events(std::ostream& stream, t_events const& events)
	{
		t_events::const_iterator const end = events.end();

		for (t_events::const_iterator event = events.begin(); event != end; ++event)
			event->export_text(stream);
	}

	template <class t_events>
	void import_events(std::istream& stream, t_events& events)
	{
		t_events::iterator const end = events.end();

		for (t_events::iterator event = events.begin(); event != end; ++event)
			event->import_text(stream);
	}

	template <class t_events>
	bool have_text(t_events const& events)
	{
		t_events::const_iterator const end = events.end();

		for (t_events::const_iterator event = events.begin(); event != end; ++event)
			if (event->has_text())
				return true;
		return false;
	}
}

struct t_editor_hero_events::t_data
{
	t_data()
	{
	}
	t_data(std::streambuf& stream, int version);

	t_built_in_events          m_built_in_events;
	t_timed_event_vector       m_timed_events;
	t_triggerable_event_vector m_triggerable_events;
	t_continuous_event_vector  m_continuous_events;
};

VA(0x0053caf0, 0x126)
t_editor_hero_events::t_data::t_data(std::streambuf& stream, int version)
{
	t_built_in_events::iterator const end = m_built_in_events.end();

	for (t_built_in_events::iterator event = m_built_in_events.begin(); event != end; ++event)
		if (!event->read(stream))
			throw t_read_failure();
	if (!read_events(stream, version, m_timed_events) || !read_events(stream, version, m_triggerable_events)
	    || !read_events(stream, version, m_continuous_events))
		throw t_read_failure();
}

VA(0x0053cc40, 0xc1)
t_editor_hero_events::t_editor_hero_events()
	: m_data(new t_data)
{
}

VA(0x0053cd10, 0x61)
t_editor_hero_events::t_editor_hero_events(std::streambuf& stream, int version)
	: m_data(new t_data(stream, version))
{
}

VA(0x0053cd80, 0x19c)
t_editor_hero_events::t_editor_hero_events(t_editor_hero_events const& other)
	: m_data(new t_data(*other.m_data))
{
}

VA(0x0053cf20, 0x137)
t_editor_hero_events::~t_editor_hero_events()
{
}

void t_editor_hero_events::export_text(std::ostream& stream) const
{
	t_data const& data = *m_data;

	export_events(stream, data.m_built_in_events);
	export_events(stream, data.m_timed_events);
	export_events(stream, data.m_triggerable_events);
	export_events(stream, data.m_continuous_events);
}

VA(0x0053d060, 0x15)
t_editor_ownable_built_in_event const& t_editor_hero_events::get_built_in_event(int event) const
{
	return m_data->m_built_in_events[event];
}

VA(0x0053d080, 0x8)
t_editor_hero_events::t_continuous_event_vector const& t_editor_hero_events::get_continuous_events() const
{
	return m_data->m_continuous_events;
}

VA(0x0053d090, 0x8)
t_editor_hero_events::t_timed_event_vector const& t_editor_hero_events::get_timed_events() const
{
	return m_data->m_timed_events;
}

VA(0x0053d0a0, 0x8)
t_editor_hero_events::t_triggerable_event_vector const& t_editor_hero_events::get_triggerable_events() const
{
	return m_data->m_triggerable_events;
}

VA(0x0053d0b0, 0x92)
bool t_editor_hero_events::has_text() const
{
	t_data const& data = *m_data;

	return have_text(data.m_built_in_events) || have_text(data.m_timed_events) || have_text(data.m_triggerable_events)
	    || have_text(data.m_continuous_events);
}

VA(0x0053d150, 0x121)
void t_editor_hero_events::import_text(std::istream& stream)
{
	try
	{
		t_data& data = *m_data;

		import_events(stream, data.m_built_in_events);
		import_events(stream, data.m_timed_events);
		import_events(stream, data.m_triggerable_events);
		import_events(stream, data.m_continuous_events);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_hero_events, t_import_text_error>();
	}
}

void t_editor_hero_events::set_built_in_event(int event, t_editor_ownable_built_in_event const& new_event)
{
	m_data->m_built_in_events[event] = new_event;
}

VA(0x0053d3f0, 0x55)
void t_editor_hero_events::set_continuous_events(t_continuous_event_vector& events)
{
	m_data->m_continuous_events.swap(events);
	events.clear();
}

VA(0x0053d450, 0x55)
void t_editor_hero_events::set_timed_events(t_timed_event_vector& events)
{
	m_data->m_timed_events.swap(events);
	events.clear();
}

VA(0x0053d4b0, 0x55)
void t_editor_hero_events::set_triggerable_events(t_triggerable_event_vector& events)
{
	m_data->m_triggerable_events.swap(events);
	events.clear();
}

bool t_editor_hero_events::write(std::streambuf& stream) const
{
	t_data const& data = *m_data;

	return write_events(stream, data.m_built_in_events) && write_vector(stream, data.m_timed_events) && write_vector(stream, data.m_triggerable_events)
	    && write_vector(stream, data.m_continuous_events);
}

VA(0x0053d510, 0x2bd)
bool operator==(t_editor_hero_events const& left, t_editor_hero_events const& right)
{
	t_editor_hero_events::t_data const& left_data = *left.m_data;
	t_editor_hero_events::t_data const& right_data = *right.m_data;

	return left_data.m_built_in_events == right_data.m_built_in_events && left_data.m_timed_events == right_data.m_timed_events
	    && left_data.m_triggerable_events == right_data.m_triggerable_events
	    && left_data.m_continuous_events == right_data.m_continuous_events;
}

VA(0x0053d7d0, 0x8)
t_script_context t_editor_abstract_scriptable_hero::get_script_context(int event)
{
	return k_built_in_event_context[event];
}

VA(0x0053d7e0, 0xb3)
void t_editor_abstract_scriptable_hero::enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
{
	t_editor_hero_events const& events = get_events();

	for (int i = 0; i < k_hero_scriptable_event_count; ++i)
		client.receive(events.get_built_in_event(i).get_script(), k_built_in_event_context[i]);

	// These run for the army of the hero, not for the hero.
	enumerate_scripts(client, events.get_timed_events(), k_script_context_army);
	enumerate_scripts(client, events.get_triggerable_events(), k_script_context_army);
	enumerate_scripts(client, events.get_continuous_events(), k_script_context_army);
}

void t_editor_abstract_scriptable_hero::enumerate_triggerable_event_names(t_editor_triggerable_event_name_enumeration_client& client) const
{
	t_editor_hero_events::t_triggerable_event_vector const&               events = get_events().get_triggerable_events();
	t_editor_hero_events::t_triggerable_event_vector::const_iterator const end = events.end();

	for (t_editor_hero_events::t_triggerable_event_vector::const_iterator event = events.begin(); event != end; ++event)
		client.receive(event->get_name());
}
