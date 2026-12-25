#include "precompiled.h"

#include "hero_events.h"

#include "enum_operators.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	template <class t_event>
	bool read_events(std::streambuf& stream, std::vector<t_counted_ptr<t_event> >& result)
	{
		int                                  count = get<unsigned short>(stream);
		std::vector<t_counted_ptr<t_event> > events;

		events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_event> event = new t_event;

			if (!event->read_from_map(stream))
				return false;
			events.push_back(event);
			count--;
		}
		result.swap(events);
		return true;
	}
}

VA(0x00738700, 0x130)
bool read_hero_built_in_events_from_map(std::streambuf& stream, t_counted_ptr<t_ownable_built_in_event> (&events)[k_hero_scriptable_event_count])
{
	for (t_hero_scriptable_event event_type = k_hero_event_begin_combat; event_type < k_hero_scriptable_event_count;
	     enum_incr(event_type))
	{
		t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;

		if (!event->read_from_map(stream))
			return false;
		events[event_type] = event;
	}
	return true;
}

VA(0x00738830, 0x13)
bool read_hero_timed_events_from_map(std::streambuf& stream, std::vector<t_counted_ptr<t_ownable_timed_event> >& events)
{
	return read_events(stream, events);
}

VA(0x00738850, 0x13)
bool read_hero_triggerable_events_from_map(std::streambuf&                                           stream,
                                           std::vector<t_counted_ptr<t_ownable_triggerable_event> >& events)
{
	return read_events(stream, events);
}

VA(0x00738870, 0x13)
bool read_hero_continuous_events_from_map(std::streambuf&                                          stream,
                                          std::vector<t_counted_ptr<t_ownable_continuous_event> >& events)
{
	return read_events(stream, events);
}
