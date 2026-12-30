#include "precompiled.h"

#include "script_event.h"

#include "script_sequence.h"

#include <assert.h>

// An empty list of actions does nothing.
t_script_event::t_script_event()
	: m_script(new t_script_action<k_script_sequence>)
{
}

// Never called: a copy shares the script of the original.
t_script_event::t_script_event(t_script_event const& other)
	: m_script(other.m_script)
{
}

t_script_event::~t_script_event()
{
}

t_abstract_script_action const& t_script_event::get_script() const
{
	assert(m_script.get() != NULL);
	return *m_script;
}

void t_script_event::set_script(t_counted_ptr<t_abstract_script_action> script)
{
	assert(script.get() != NULL);
	m_script = script;
}

bool t_script_event::read(std::streambuf& stream, i32 version)
{
	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct(stream, version);

	if (script.get() == NULL)
		return false;
	m_script = script;
	return true;
}

bool t_script_event::read_from_map(std::streambuf& stream, i32 map_format_version)
{
	t_counted_ptr<t_abstract_script_action> script = t_abstract_script_action::reconstruct_from_map(stream);

	if (script.get() == NULL)
		return false;
	m_script = script;
	return true;
}

bool t_script_event::write(std::streambuf& stream) const
{
	return m_script->write(stream);
}

// Never called.
t_script_event& t_script_event::operator=(t_script_event const& other)
{
	m_script = other.m_script;
	return *this;
}
