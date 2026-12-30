#include "precompiled.h"

#include "timed_event.h"

#include "streambuf_operators.h"

namespace
{
	// The version of the discrete event inside. It has had only one.
	inline i32 to_base_map_format_version(i32)
	{
		return 0;
	}
}

// The first day of the game is day 0 here and day 1 in the event.
bool t_timed_event::is_active_on_day(i32 day) const
{
	day++;
	return day == get_first_occurrence()
	    || (day > get_first_occurrence() && get_recurrence_interval() != k_never_recurs
         && (day - get_first_occurrence()) % get_recurrence_interval() == 0);
}

bool t_timed_event::read(std::streambuf& stream, i32 version)
{
	if (!t_discrete_event::read(stream, version))
		return false;
	m_first_occurrence = get<u16>(stream);
	m_recurrence_interval = get<u16>(stream);
	return true;
}

bool t_timed_event::read_from_map(std::streambuf& stream, i32 map_format_version)
{
	if (!t_discrete_event::read_from_map(stream, to_base_map_format_version(map_format_version)))
		return false;

	// The map editor names its events; the game has no use for it.
	std::string name;

	if (!read_string16(stream, name))
		return false;
	m_first_occurrence = get<u16>(stream);
	m_recurrence_interval = get<u16>(stream);
	return true;
}

bool t_timed_event::write(std::streambuf& stream) const
{
	if (!t_discrete_event::write(stream))
		return false;
	put<u16>(stream, m_first_occurrence);
	put<u16>(stream, m_recurrence_interval);
	return true;
}
