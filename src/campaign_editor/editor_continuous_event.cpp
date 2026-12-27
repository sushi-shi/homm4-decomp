#include "stdafx.h"

#include "editor_continuous_event.h"

#include "campaign_editor_strings.h"

VA(0x00573c60, 0x168)
t_editor_continuous_event::t_editor_continuous_event()
	: t_editor_named_event(k_default_continuous_event_name_str)
{
}

VA(0x00573dd0, 0xb6)
t_editor_continuous_event::t_editor_continuous_event(std::streambuf& stream, int version)
	: t_editor_script_event(stream, 0), t_editor_named_event(k_default_continuous_event_name_str)
{
	if (!t_editor_named_event::read(stream, 0))
		throw t_read_failure();
}

VA(0x00573e90, 0x14e)
bool t_editor_continuous_event::read(std::streambuf& stream, int version)
{
	try
	{
		t_editor_continuous_event(stream, version).swap(*this);
	}
	catch (t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x00573fe0, 0x30)
bool t_editor_continuous_event::write(std::streambuf& stream) const
{
	return t_editor_script_event::write(stream) && t_editor_named_event::write(stream);
}
