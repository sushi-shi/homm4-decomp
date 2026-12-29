#include "stdafx.h"

#include "editor_script_event.h"

#include "editor_script_action_io.h"
#include "editor_script_action_subtypes.h"
#include "streambuf_operators.h"

char const* t_editor_script_event::t_read_failure::what() const
{
	return "";
}

VA(0x005a7730, 0x11)
bool operator==(t_editor_script_event const& left, t_editor_script_event const& right)
{
	return left.get_script().equals(right.get_script());
}

VA(0x005a7750, 0x4e)
void t_editor_script_event::set_script(std::auto_ptr<t_editor_script_action> script)
{
	m_script.reset(script);
}

VA(0x005a77a0, 0x52)
t_editor_script_event::t_editor_script_event()
	: m_script(std::auto_ptr<t_editor_script_action>(new t_editor_script_sequence))
{
}

VA(0x005a7800, 0x12c)
t_editor_script_event::t_editor_script_event(std::streambuf& stream, int version)
{
	m_script.reset(read_script_action(stream));
	if (m_script.get() == NULL)
		throw t_read_failure();
}

VA(0x005a7930, 0xf)
t_editor_script_event::t_editor_script_event(t_editor_script_event const& other)
	: m_script(other.m_script)
{
}

VA(0x005a7940, 0x2b)
t_editor_script_event::~t_editor_script_event()
{
}

VA(0x005a7970, 0x12)
void t_editor_script_event::export_text(std::ostream& stream) const
{
	m_script->export_text(stream);
}

VA(0x005a7990, 0xa)
bool t_editor_script_event::has_text() const
{
	return m_script->has_text();
}

VA(0x005a79a0, 0x125)
void t_editor_script_event::import_text(std::istream& stream)
{
	try
	{
		m_script->import_text(stream);
	}
	catch (t_typed_import_text_error<t_editor_script_action, t_import_text_error> const&)
	{
		throw t_import_error();
	}
}

VA(0x005a7ad0, 0x11)
bool t_editor_script_event::write(std::streambuf& stream) const
{
	return write_script_action(stream, *m_script);
}

VA(0x005a7af0, 0xe6)
bool read_old_script_event(std::streambuf& stream, t_editor_script_event& event)
{
	try
	{
		if (!get<bool>(stream))
			return true;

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
