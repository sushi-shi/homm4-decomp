// The name of an event, by which the lists of the editor and the scripts know it.
#ifndef EDITOR_NAMED_EVENT_H
#define EDITOR_NAMED_EVENT_H

#include <streambuf>
#include <string>

#include "fixed_ints.h"

// False for a name of nothing but blanks.
bool is_valid_event_name(std::string const& name);

class t_editor_named_event
{
public:
	t_editor_named_event(std::string const& name)
		: m_name(name)
	{
	}

	t_editor_named_event(t_editor_named_event const& other)
		: m_name(other.m_name)
	{
	}

	std::string const& get_name() const
	{
		return m_name;
	}
	bool read(std::streambuf& stream, i32 version);
	void set_name(std::string const& name)
	{
		m_name = name;
	}
	void swap(t_editor_named_event& other)
	{
		m_name.swap(other.m_name);
	}
	bool write(std::streambuf& stream) const;

	friend bool operator==(t_editor_named_event const& left, t_editor_named_event const& right);

private:
	std::string m_name;
};

inline bool operator==(t_editor_named_event const& left, t_editor_named_event const& right)
{
	return left.m_name == right.m_name;
}

#endif
