// A rectangle of the screen with the windows that show there.
#ifndef WINDOW_RECT_H
#define WINDOW_RECT_H

#include "counted_ptr.h"
#include "screen_rect.h"

#include <list>

class t_window;

class t_window_list : public std::list<t_counted_ptr<t_window> >
{
}; // SIZE(t_window_list, 0xc)

struct t_window_rect : public t_screen_rect
{
	t_window_rect(t_screen_rect const& rect)
		: t_screen_rect(rect)
	{
	}
	t_window_rect(t_screen_rect const& rect, t_window* window);

	t_window_list windows;
}; // SIZE(t_window_rect, 0x1c)

#endif
