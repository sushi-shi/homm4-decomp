// The scroll with the date above the adventure map. It closes and opens again
// when a new day begins.
#ifndef DAY_SCROLL_WINDOW_H
#define DAY_SCROLL_WINDOW_H

#include "fixed_ints.h"
#include "scroll_window.h"

class t_day_scroll_window : public t_scroll_window
{
public:
	t_day_scroll_window();

	void init(t_screen_point point, t_window* parent, i32 day);
	void new_day(i32 day);

protected:
	virtual void on_closed();

	i32 m_day;
};

#endif
