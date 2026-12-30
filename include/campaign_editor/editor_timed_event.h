// An event of the editor's map that happens on a day of the game, and again after each interval.
#ifndef EDITOR_TIMED_EVENT_H
#define EDITOR_TIMED_EVENT_H

#include "fixed_ints.h"
#include "editor_discrete_event.h"
#include "editor_named_event.h"

// The interval of an event that happens only once.
i32 const k_never_recurs = 0;

class t_editor_timed_event : public t_editor_discrete_event, public t_editor_named_event
{
public:
	t_editor_timed_event();
	t_editor_timed_event(std::streambuf& stream, i32 version);

	i32 get_first_occurrence() const
	{
		return m_first_occurrence;
	}
	i32 get_recurrence_interval() const
	{
		return m_recurrence_interval;
	}
	bool read(std::streambuf& stream, i32 version);
	void set_first_occurrence(i32 first_occurrence)
	{
		m_first_occurrence = first_occurrence;
	}
	void set_recurrence_interval(i32 recurrence_interval)
	{
		m_recurrence_interval = recurrence_interval;
	}
	void swap(t_editor_timed_event& other)
	{
		t_editor_discrete_event::swap(other);
		t_editor_named_event::swap(other);
		std::swap(m_first_occurrence, other.m_first_occurrence);
		std::swap(m_recurrence_interval, other.m_recurrence_interval);
	}
	bool write(std::streambuf& stream) const;

	friend bool operator==(t_editor_timed_event const& left, t_editor_timed_event const& right);

private:
	i32 m_first_occurrence;    // counted from 1
	i32 m_recurrence_interval; // or k_never_recurs
};

inline bool operator==(t_editor_timed_event const& left, t_editor_timed_event const& right)
{
	return static_cast<t_editor_discrete_event const&>(left) == static_cast<t_editor_discrete_event const&>(right)
	    && static_cast<t_editor_named_event const&>(left) == static_cast<t_editor_named_event const&>(right)
	    && left.m_first_occurrence == right.m_first_occurrence
	    && left.m_recurrence_interval == right.m_recurrence_interval;
}

// Of a map or a town of an old map, which has neither message nor materials.
bool read_old_timed_event(std::streambuf& stream, t_editor_timed_event& event);

#endif
