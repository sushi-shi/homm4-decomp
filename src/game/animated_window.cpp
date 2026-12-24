#include "precompiled.h"

#include "animated_window.h"

#include "counted_ptr.h"

#include "va.h"

VA(0x0051ef50, 0x269)
t_animated_window::t_animated_window(t_cached_ptr<t_animation> const& animation, t_screen_point point, int speed,
                                     t_window* parent)
	: t_bitmap_group_window(t_cached_ptr<t_bitmap_group>(animation), point, *animation->get_frame_order().begin(), parent),
	  t_idle_processor(0, 20)
{
	m_frame_position = 0;
	set_delay(animation->get_frame_delay() * 100 / speed);
	m_start = 0;
	m_frame_order = animation->get_frame_order();
	m_end = m_frame_order.size();
	m_is_looping = true;
}

void t_animated_window::on_animation_end()
{
}

VA(0x0051f380, 0xe2)
void t_animated_window::on_idle()
{
	if (!is_visible() || !is_open())
		return;
	++m_frame_position;
	if (m_frame_position >= m_end)
	{
		if (!m_is_looping)
		{
			t_counted_ptr<t_animated_window> self = this; // the handler may close the window

			suspend_idle_processing();
			on_animation_end();
			m_end_handler(this);
			return;
		}
		m_frame_position = m_start;
	}
	set_frame(m_frame_position);
}
