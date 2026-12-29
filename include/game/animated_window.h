// A window that shows an animation, once or again and again.
#ifndef ANIMATED_WINDOW_H
#define ANIMATED_WINDOW_H

#include "animation.h"
#include "bitmap_group_window.h"
#include "cached_ptr.h"
#include "handler.h"
#include "idle_processor.h"
#include "screen_point.h"

#include <vector>

int const k_normal_animation_speed = 100;

class t_animated_window : public t_bitmap_group_window, public t_idle_processor
{
public:
	// speed is in percent.
	t_animated_window(t_cached_ptr<t_animation> const& animation, t_screen_point point, int speed, t_window* parent);

	void enable_animation(bool enabled)
	{
		if (enabled == is_active())
			return;
		if (enabled)
			resume_idle_processing();
		else
			suspend_idle_processing();
	}
	t_handler_1<t_window*> get_end_handler() const
	{
		return m_end_handler;
	}
	// Shows the frames from start up to the one before end.
	void set_range(int start, int end, bool is_looping)
	{
		m_start = start;
		m_end = end;
		m_is_looping = is_looping;
	}
	// frame is a place in the order of the frames, not the number of a layer.
	void set_frame(int frame)
	{
		m_frame_position = frame;
		t_bitmap_group_window::set_frame(m_frame_order[frame]);
	}
	// The handler is called when an animation that is shown once has ended.
	void set_end_handler(t_handler_1<t_window*> handler)
	{
		m_end_handler = handler;
	}

protected:
	virtual void on_animation_end();
	virtual void on_idle();

	bool                   m_is_looping;
	int                    m_start;
	int                    m_end;
	t_handler_1<t_window*> m_end_handler;
	int                    m_frame_position;
	std::vector<int>       m_frame_order;
}; // SIZE(t_animated_window, 0x11c)

#endif
