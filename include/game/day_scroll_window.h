// The scroll with the date above the adventure map. It closes and opens again
// when a new day begins.
#ifndef DAY_SCROLL_WINDOW_H
#define DAY_SCROLL_WINDOW_H

#include "scroll_window.h"

class t_day_scroll_window : public t_scroll_window
{
public:
	t_day_scroll_window();

	void init(t_screen_point point, t_window* parent, int day);
	void new_day(int day);

protected:
	virtual void on_closed();

	int m_day;
}; // SIZE(t_day_scroll_window, 0x48)

#endif
