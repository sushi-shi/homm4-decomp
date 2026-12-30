// An event that happens on a day of the game, and again after each interval.
#ifndef TIMED_EVENT_H
#define TIMED_EVENT_H

#include <assert.h>

#include "fixed_ints.h"
#include "discrete_event.h"

// The interval of an event that happens only once.
i32 const k_never_recurs = 0;

class t_timed_event : public t_discrete_event
{
public:
	t_timed_event()
		: m_first_occurrence(0), m_recurrence_interval(k_never_recurs)
	{
	}
	virtual ~t_timed_event() = 0;

	i32  get_first_occurrence() const;
	i32  get_recurrence_interval() const;
	bool is_active_on_day(i32 day) const;
	void set_first_occurrence(i32 new_first_occurrence);
	void set_recurrence_interval(i32 new_recurrence_interval);

protected:
	bool read(std::streambuf& stream, i32 version);
	bool read_from_map(std::streambuf& stream, i32 map_format_version);
	bool write(std::streambuf& stream) const;

private:
	i32 m_first_occurrence;    // counted from 1; 0 for never
	i32 m_recurrence_interval; // or k_never_recurs
};

inline t_timed_event::~t_timed_event()
{
}

inline i32 t_timed_event::get_first_occurrence() const
{
	return m_first_occurrence;
}

inline i32 t_timed_event::get_recurrence_interval() const
{
	return m_recurrence_interval;
}

inline void t_timed_event::set_first_occurrence(i32 new_first_occurrence)
{
	assert(new_first_occurrence >= 1);
	m_first_occurrence = new_first_occurrence;
}

inline void t_timed_event::set_recurrence_interval(i32 new_recurrence_interval)
{
	assert(new_recurrence_interval >= 0);
	m_recurrence_interval = new_recurrence_interval;
}

#endif
