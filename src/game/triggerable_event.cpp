#include "precompiled.h"

#include "triggerable_event.h"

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

VA(0x008c8d70, 0x39)
bool t_triggerable_event::read(std::streambuf& stream, int version)
{
	return t_discrete_event::read(stream, version) && read_string16(stream, m_name);
}

VA(0x008c8db0, 0x36)
bool t_triggerable_event::read_from_map(std::streambuf& stream, int map_format_version)
{
	return t_discrete_event::read_from_map(stream, to_base_map_format_version(map_format_version))
	    && read_string16(stream, m_name);
}

VA(0x008c8df0, 0x69)
bool t_triggerable_event::write(std::streambuf& stream) const
{
	return t_discrete_event::write(stream) && write_string16(stream, m_name);
}
