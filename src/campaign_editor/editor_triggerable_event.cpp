#include "stdafx.h"

#include "editor_triggerable_event.h"

#include "campaign_editor_strings.h"

VA(0x005bbc40, 0x17f)
t_editor_triggerable_event::t_editor_triggerable_event()
	: t_editor_named_event(k_default_triggerable_event_name_str)
{
}

inline t_editor_triggerable_event::t_editor_triggerable_event(std::streambuf& stream, int version)
	: t_editor_discrete_event(stream, 0), t_editor_named_event(k_default_triggerable_event_name_str)
{
	if (!t_editor_named_event::read(stream, 0))
		throw t_read_failure();
}

VA(0x005bbdc0, 0x19b)
bool t_editor_triggerable_event::read(std::streambuf& stream, int version)
{
	try
	{
		t_editor_triggerable_event(stream, version).swap(*this);
	}
	catch (t_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005bbf60, 0x30)
bool t_editor_triggerable_event::write(std::streambuf& stream) const
{
	return t_editor_discrete_event::write(stream) && t_editor_named_event::write(stream);
}
