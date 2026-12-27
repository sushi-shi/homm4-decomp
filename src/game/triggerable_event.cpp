#include "precompiled.h"

#include "triggerable_event.h"

#include "streambuf_operators.h"

namespace
{
	// The version of the discrete event inside. It has had only one.
	inline i32 to_base_map_format_version(i32)
	{
		return 0;
	}
}

bool t_triggerable_event::read(std::streambuf& stream, i32 version)
{
	return t_discrete_event::read(stream, version) && read_string16(stream, m_name);
}

bool t_triggerable_event::read_from_map(std::streambuf& stream, i32 map_format_version)
{
	return t_discrete_event::read_from_map(stream, to_base_map_format_version(map_format_version))
	    && read_string16(stream, m_name);
}

bool t_triggerable_event::write(std::streambuf& stream) const
{
	return t_discrete_event::write(stream) && write_string16(stream, m_name);
}
