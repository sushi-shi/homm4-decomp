// What the owners of events on the editor's map do with whole lists of them.
#ifndef EDITOR_EVENT_LISTS_H
#define EDITOR_EVENT_LISTS_H

#include <iosfwd>
#include <streambuf>
#include <vector>

#include "fixed_ints.h"
#include "editor_script_enumeration_client.h"
#include "streambuf_operators.h"

template <class t_events>
bool write_events(std::streambuf& stream, t_events const& events)
{
	typename t_events::const_iterator const end = events.end();

	for (typename t_events::const_iterator event = events.begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

template <class t_event>
void enumerate_scripts(t_editor_script_action_enumeration_client& client, std::vector<t_event> const& events,
                       t_script_context context)
{
	typename std::vector<t_event>::const_iterator const end = events.end();

	for (typename std::vector<t_event>::const_iterator event = events.begin(); event != end; ++event)
		client.receive(event->get_script(), context);
}

template <class t_event>
bool write_vector(std::streambuf& stream, std::vector<t_event> const& events)
{
	put<u16>(stream, events.size());
	return write_events(stream, events);
}

template <class t_events>
void export_events(std::ostream& stream, t_events const& events)
{
	typename t_events::const_iterator const end = events.end();

	for (typename t_events::const_iterator event = events.begin(); event != end; ++event)
		event->export_text(stream);
}

template <class t_events>
void import_events(std::istream& stream, t_events& events)
{
	typename t_events::iterator end = events.end();

	for (typename t_events::iterator event = events.begin(); event != end; ++event)
		event->import_text(stream);
}

template <class t_events>
bool have_text(t_events const& events)
{
	typename t_events::const_iterator const end = events.end();

	for (typename t_events::const_iterator event = events.begin(); event != end; ++event)
		if (event->has_text())
			return true;
	return false;
}

#endif
