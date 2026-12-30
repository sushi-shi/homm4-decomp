#include "va.h"

#include "editor_timed_event.h"

#include <limits.h>

#include "campaign_editor_strings.h"
#include "editor_script_action_io.h"
#include "streambuf_operators.h"

namespace
{
	// Both day controls use a signed short, even though the file holds unsigned shorts.
	int const k_maximum_day = SHRT_MAX;
}

VA(0x005b62e0, 0x166)
t_editor_timed_event::t_editor_timed_event()
	: t_editor_named_event(k_default_timed_event_name_str), m_first_occurrence(1), m_recurrence_interval(k_never_recurs)
{
}

VA(0x005b6450, 0x19b)
t_editor_timed_event::t_editor_timed_event(std::streambuf& stream, int version)
	: t_editor_discrete_event(stream, 0), t_editor_named_event(k_default_timed_event_name_str)
{
	if (!t_editor_named_event::read(stream, 0))
		throw t_read_failure();
	try
	{
		m_first_occurrence = get<unsigned short>(stream);
		if (m_first_occurrence < 1 || m_first_occurrence > k_maximum_day)
			throw t_read_failure();
		m_recurrence_interval = get<unsigned short>(stream);
		if (m_recurrence_interval < 0 || m_recurrence_interval > k_maximum_day)
			throw t_read_failure();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_read_failure();
	}
}

VA(0x005b65f0, 0x150)
bool t_editor_timed_event::read(std::streambuf& stream, int version)
{
	try
	{
		t_editor_timed_event(stream, version).swap(*this);
	}
	catch (t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005b6740, 0xe8)
bool t_editor_timed_event::write(std::streambuf& stream) const
{
	if (!t_editor_discrete_event::write(stream) || !t_editor_named_event::write(stream))
		return false;
	try
	{
		put<unsigned short>(stream, m_first_occurrence);
		put<unsigned short>(stream, m_recurrence_interval);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005b6830, 0x20e)
bool read_old_timed_event(std::streambuf& stream, t_editor_timed_event& event)
{
	try
	{
		int version = get<unsigned short>(stream);

		if (version != 0)
			return false;

		std::string name;

		if (!read_string16(stream, name))
			return false;
		if (!is_valid_event_name(name))
			name = k_default_timed_event_name_str;
		event.set_name(name);

		int first_occurrence = get<unsigned short>(stream);

		if (first_occurrence < 1 || first_occurrence > k_maximum_day)
			return false;
		event.set_first_occurrence(first_occurrence);

		int recurrence_interval = get<unsigned short>(stream);

		if (recurrence_interval < 0 || recurrence_interval > k_maximum_day)
			return false;
		event.set_recurrence_interval(recurrence_interval);

		std::auto_ptr<t_editor_script_action> script(read_script_action(stream));

		if (script.get() == NULL)
			return false;
		event.set_script(script);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}
