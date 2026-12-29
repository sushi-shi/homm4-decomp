#include "precompiled.h"

#include "editor_named_event.h"

#include <algorithm>
#include <cctype>

#include "streambuf_operators.h"

bool t_editor_named_event::read(std::streambuf& stream, i32 version)
{
	std::string name;

	if (!read_string16(stream, name) || !is_valid_event_name(name))
		return false;
	m_name.swap(name);
	return true;
}

bool t_editor_named_event::write(std::streambuf& stream) const
{
	return write_string16(stream, m_name);
}

bool is_valid_event_name(std::string const& name)
{
	return std::any_of(name.begin(), name.end(), [](u8 byte) { return !std::isspace(byte); });
}
