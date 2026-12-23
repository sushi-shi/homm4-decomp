#include "precompiled.h"

#include "continuous_event.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	// The version of the script event inside. It has had only one.
	inline int to_base_map_format_version(int)
	{
		return 0;
	}
}

VA(0x0063bda0, 0x36)
bool t_continuous_event::read_from_map(std::streambuf& stream, int map_format_version)
{
	return t_script_event::read_from_map(stream, to_base_map_format_version(map_format_version))
	    && read_string16(stream, m_name);
}
