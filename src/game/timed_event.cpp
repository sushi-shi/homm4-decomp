#include "precompiled.h"

#include "timed_event.h"

#include "streambuf_operators.h"
#include "va.h"

namespace
{
	// The version of the discrete event inside. It has had only one.
	inline int to_base_map_format_version(int)
	{
		return 0;
	}
}

// The first day of the game is day 0 here and day 1 in the event.
VA(0x0088c630, 0x2b)
bool t_timed_event::is_active_on_day(int day) const
{
	day++;
	return day == get_first_occurrence()
	    || (day > get_first_occurrence() && get_recurrence_interval() != 0
	        && (day - get_first_occurrence()) % get_recurrence_interval() == 0);
}

VA(0x0088c660, 0x9b)
bool t_timed_event::read(std::streambuf& stream, int version)
{
	if (!t_discrete_event::read(stream, version))
		return false;
	m_first_occurrence = get<unsigned short>(stream);
	m_recurrence_interval = get<unsigned short>(stream);
	return true;
}

VA(0x0088c700, 0x173)
bool t_timed_event::read_from_map(std::streambuf& stream, int map_format_version)
{
	if (!t_discrete_event::read_from_map(stream, to_base_map_format_version(map_format_version)))
		return false;

	// The map editor names its events; the game has no use for it.
	std::string name;

	if (!read_string16(stream, name))
		return false;
	m_first_occurrence = get<unsigned short>(stream);
	m_recurrence_interval = get<unsigned short>(stream);
	return true;
}

VA(0x0088c880, 0x8d)
bool t_timed_event::write(std::streambuf& stream) const
{
	if (!t_discrete_event::write(stream))
		return false;
	put<unsigned short>(stream, m_first_occurrence);
	put<unsigned short>(stream, m_recurrence_interval);
	return true;
}
