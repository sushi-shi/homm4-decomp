// A bar that grows with the progress of something.
#ifndef PROGRESS_BAR_H
#define PROGRESS_BAR_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "progress_handler.h"
#include "screen_point.h"
#include "window.h"

class t_bitmap_layer_window;

class t_progress_bar : public t_window, public t_progress_handler
{
public:
	t_progress_bar(t_screen_point point, t_window* parent, char const* bar_name);

protected:
	virtual void update_progress();

	t_bitmap_layer_window*       m_bar;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	int                          m_width;      // of the full bar
	unsigned long                m_paint_time; // when the bar was last painted
}; // SIZE(t_progress_bar, 0xe4)

#endif
