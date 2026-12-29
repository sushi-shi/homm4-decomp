// A window that shows something for a time and closes by itself, such as the numbers that
// rise above a hurt creature.
#ifndef TIMED_WINDOW_H
#define TIMED_WINDOW_H

#include "handler.h"
#include "idle_processor.h"
#include "screen_point.h"
#include "window.h"

int const k_text_duration = 3000; // of a text that rises above a place, if no speed says otherwise
int const k_text_drift_delay = 100;

// All times are in milliseconds.
class t_timed_window : public t_window, public t_idle_processor
{
public:
	t_timed_window(t_screen_point point, t_window* parent, int duration, t_screen_point drift, int drift_delay);

	t_screen_point const& get_drift() const
	{
		return m_drift;
	}
	t_screen_point get_total_drift() const
	{
		return m_drift * m_duration / m_drift_delay;
	}
	void set_drift(t_screen_point const& drift)
	{
		m_drift = drift;
	}
	void set_end_handler(t_handler_1<t_window*> handler)
	{
		m_end_handler = handler;
	}
	virtual void update_size();

protected:
	virtual void add_child(t_window* child);
	virtual void on_idle();

	t_screen_point         m_drift; // how far the window moves at a time
	int                    m_drift_delay;
	t_handler_1<t_window*> m_end_handler;
	int                    m_duration; // what is left of it
	unsigned long          m_last_drift_time;
	unsigned long          m_last_time;
}; // SIZE(t_timed_window, 0xfc)

#endif
