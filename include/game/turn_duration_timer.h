// Counts the time that a player has for a turn, and ends the turn.
//
// Evidence: partial, from the constructor (0x008c8f00) and from suspend (0x008c9330).
#ifndef TURN_DURATION_TIMER_H
#define TURN_DURATION_TIMER_H

#include "counted_object.h"
#include "counted_ptr.h"
#include "idle_processor.h"

class t_adventure_frame;
class t_adventure_map;

class t_turn_duration_timer : public t_idle_processor, public t_counted_object
{
public:
	explicit t_turn_duration_timer(t_adventure_frame* frame);

	void suspend(bool is_suspended); // each call with true needs one with false

protected:
	virtual void on_idle();

	char               m_unknown_24[4];
	t_adventure_frame* m_frame;
	t_adventure_map*   m_map;
	char               m_unknown_30[4];
	unsigned long      m_last_time; // when the time was counted for the last time
	int                m_suspend_count;
};

// The time stands still while one of these exists.
class t_turn_duration_timer_suspender
{
public:
	t_turn_duration_timer_suspender(t_counted_ptr<t_turn_duration_timer> timer)
		: m_timer(timer)
	{
		if (m_timer.get() != 0)
			m_timer->suspend(true);
	}
	~t_turn_duration_timer_suspender()
	{
		if (m_timer.get() != 0)
			m_timer->suspend(false);
	}

private:
	t_counted_ptr<t_turn_duration_timer> m_timer;
};

#endif
