#include "stdafx.h"

#include "editor_named_event.h"

#include <algorithm>
#include <ctype.h>
#include <functional>

#include "streambuf_operators.h"

VA(0x0057e110, 0x14a)
bool t_editor_named_event::read(std::streambuf& stream, int version)
{
	std::string name;

	if (!read_string16(stream, name) || !is_valid_event_name(name))
		return false;
	m_name.swap(name);
	return true;
}

VA(0x0057e260, 0x62)
bool t_editor_named_event::write(std::streambuf& stream) const
{
	return write_string16(stream, m_name);
}

VA(0x0057e2d0, 0x54)
bool is_valid_event_name(std::string const& name)
{
	return std::find_if(name.begin(), name.end(), std::not1(std::ptr_fun(isspace))) != name.end();
}
