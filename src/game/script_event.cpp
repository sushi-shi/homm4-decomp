#include "precompiled.h"

#include "script_event.h"

#include "script_sequence.h"
#include "va.h"

#include <assert.h>

// An empty list of actions does nothing.
VA(0x00827cd0, 0x7d)
t_script_event::t_script_event()
	: m_script(new t_script_action<k_script_sequence>)
{
}

// Dead in retail (never called): a copy shares the script of the original.
t_script_event::t_script_event(t_script_event const& other)
	: m_script(other.m_script)
{
}

VA(0x00827d50, 0x57)
t_script_event::~t_script_event()
{
}

// Evidence: no call of it is left in the program under this name. Its bytes are those of any function that returns the
// pointer at +8, so the linker may have folded it with one.
t_abstract_script_action const& t_script_event::get_script() const
{
	assert(m_script.get() != 0);
	return *m_script;
}

VA(0x00827db0, 0x75)
void t_script_event::set_script(t_counted_ptr<t_abstract_script_action> script)
{
	assert(script.get() != 0);
	m_script = script;
}

VA(0x00827e30, 0xb3)
bool t_script_event::read(std::streambuf& stream, int version)
{
	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, version);

	if (script.get() == 0)
		return false;
	m_script = script;
	return true;
}

VA(0x00827ef0, 0xae)
bool t_script_event::read_from_map(std::streambuf& stream, int map_format_version)
{
	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct_from_map(stream);

	if (script.get() == 0)
		return false;
	m_script = script;
	return true;
}

VA(0x00827fa0, 0x10)
bool t_script_event::write(std::streambuf& stream) const
{
	return m_script->write(stream);
}

// Dead in retail (never called).
t_script_event& t_script_event::operator=(t_script_event const& other)
{
	m_script = other.m_script;
	return *this;
}
