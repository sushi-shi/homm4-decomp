// An event that happens on a day of the game, and again after each interval.
#ifndef TIMED_EVENT_H
#define TIMED_EVENT_H

#include <assert.h>

#include "discrete_event.h"

// The interval of an event that happens only once. The name is ours, as in the campaign editor.
int const k_never_recurs = 0;

class t_timed_event : public t_discrete_event
{
public:
	t_timed_event()
		: m_first_occurrence(0), m_recurrence_interval(k_never_recurs)
	{
	}
	virtual ~t_timed_event() = 0;

	int  get_first_occurrence() const;
	int  get_recurrence_interval() const;
	bool is_active_on_day(int day) const;
	void set_first_occurrence(int new_first_occurrence);
	void set_recurrence_interval(int new_recurrence_interval);

protected:
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream, int map_format_version);
	bool write(std::streambuf& stream) const;

private:
	int m_first_occurrence;    // counted from 1; 0 for never
	int m_recurrence_interval; // or k_never_recurs
}; // SIZE(t_timed_event, 0x40)

inline t_timed_event::~t_timed_event()
{
}

inline int t_timed_event::get_first_occurrence() const
{
	return m_first_occurrence;
}

inline int t_timed_event::get_recurrence_interval() const
{
	return m_recurrence_interval;
}

inline void t_timed_event::set_first_occurrence(int new_first_occurrence)
{
	assert(new_first_occurrence >= 1);
	m_first_occurrence = new_first_occurrence;
}

inline void t_timed_event::set_recurrence_interval(int new_recurrence_interval)
{
	assert(new_recurrence_interval >= 0);
	m_recurrence_interval = new_recurrence_interval;
}

#endif
