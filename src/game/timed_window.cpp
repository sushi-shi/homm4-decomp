#include "precompiled.h"

#include "timed_window.h"

#include "va.h"

int const k_idle_delay = 20;

VA(0x0088c930, 0xd4)
t_timed_window::t_timed_window(t_screen_point point, t_window* parent, int duration, t_screen_point drift, int drift_delay)
	: t_window(t_screen_rect(point.x, point.y, point.x, point.y), k_invisible, parent), t_idle_processor(0, k_idle_delay)
{
	m_duration = duration;
	m_drift = drift;
	m_drift_delay = drift_delay;
	m_last_time = get_time();
	m_last_drift_time = m_last_time;
}

VA(0x0088cab0, 0x5)
void t_timed_window::update_size()
{
	set_size_from_children();
}

VA(0x0088cac0, 0xa9)
void t_timed_window::add_child(t_window* child)
{
	t_window::add_child(child);

	t_screen_rect rect = get_screen_rect();

	if (rect.height() == 0)
		rect = child->get_screen_rect();
	else
		rect = get_extent(rect, child->get_screen_rect());
	move_screen_rect(rect, false);
}

// Retail bug: a window that is to move only across or only up stays where it is. A text over the
// battlefield that would leave it at the left or at the top loses this part of its movement, and
// with it the other one.
VA(0x0088cb70, 0xc2)
void t_timed_window::on_idle()
{
	int elapsed = elapsed_time(m_last_time);

	m_last_time = get_time();
	m_duration -= elapsed;
	if (m_duration <= 0)
	{
		m_end_handler(this);
		close();
		return;
	}
	if (m_drift.x == 0 || m_drift.y == 0)
		return;
	if (elapsed_time(m_last_drift_time) < m_drift_delay)
		return;
	m_last_drift_time = get_time();
	move_screen_rect(get_screen_rect() + m_drift, true);
}
