// The name of an event, by which the lists of the editor and the scripts know it.
//
// Evidence: a base of the events with a name; no type information names it, because it is never
// thrown and has no virtual function. Its name and those of the members are ours.
#ifndef EDITOR_NAMED_EVENT_H
#define EDITOR_NAMED_EVENT_H

#include <streambuf>
#include <string>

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
	bool read(std::streambuf& stream, int version);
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
}; // SIZE(t_editor_named_event, 0x10)

inline bool operator==(t_editor_named_event const& left, t_editor_named_event const& right)
{
	return left.m_name == right.m_name;
}

#endif
