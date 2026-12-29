// What the owners of events on the editor's map do with whole lists of them.
//
// Evidence: the calls that the compiler copied and did not copy in the armies, the heroes, the
// garrisons and the towns agree with these helpers. Their names and this file are ours.
#ifndef EDITOR_EVENT_LISTS_H
#define EDITOR_EVENT_LISTS_H

#include <iosfwd>
#include <streambuf>
#include <vector>

#include "editor_script_enumeration_client.h"
#include "streambuf_operators.h"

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

	std::vector<t_event>::const_iterator const end = events.end();

	for (std::vector<t_event>::const_iterator event = events.begin(); event != end; ++event)
		if (!event->write(stream))
			return false;
	return true;
}

template <class t_events>
void export_events(std::ostream& stream, t_events const& events)
{
	t_events::const_iterator const end = events.end();

	for (t_events::const_iterator event = events.begin(); event != end; ++event)
		event->export_text(stream);
}

// Evidence: with the iterator declared in the loop, import_text of the towns (0x005b8c80), which
// reads four lists, calls string::_Tidy in its handler. The original has a copy of it there.
template <class t_events>
void import_events(std::istream& stream, t_events& events)
{
	t_events::iterator event;
	t_events::iterator end = events.end();

	for (event = events.begin(); event != end; ++event)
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

#endif
