// Counts the time that a player has for a turn, shows what is left of it, and ends the turn.
#ifndef TURN_DURATION_TIMER_H
#define TURN_DURATION_TIMER_H

#include "fixed_ints.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "idle_processor.h"
#include "text_window.h"

class t_adventure_frame;
class t_adventure_map;

class t_turn_duration_timer : private t_idle_processor, public t_counted_object
{
public:
	explicit t_turn_duration_timer(t_adventure_frame* frame);

	virtual ~t_turn_duration_timer();

	virtual void on_idle();
	void         suspend(bool is_suspended); // each call with true needs one with false

protected:
	void         on_time_expired();
	void         update_text();

	t_counted_ptr<t_text_window> m_window;
	t_adventure_frame*           m_frame;
	t_adventure_map*             m_map;
	i32                          m_seconds; // what the window shows
	u32                          m_last_time; // when the time was counted for the last time
	i32                          m_suspend_count;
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
