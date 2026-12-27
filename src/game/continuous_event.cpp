#include "precompiled.h"

#include "continuous_event.h"
#include "streambuf_operators.h"

namespace
{
	// The version of the script event inside. It has had only one.
	inline i32 to_base_map_format_version(i32)
	{
		return 0;
	}
}

bool t_continuous_event::read_from_map(std::streambuf& stream, i32 map_format_version)
{
	return t_script_event::read_from_map(stream, to_base_map_format_version(map_format_version))
	    && read_string16(stream, m_name);
}
