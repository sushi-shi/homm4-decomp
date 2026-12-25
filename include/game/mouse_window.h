// The window of a mouse cursor.
#ifndef MOUSE_WINDOW_H
#define MOUSE_WINDOW_H

#include "screen_point.h"
#include "window.h"

class t_mouse_window : public t_window
{
public:
	t_mouse_window(t_screen_point hot_spot);
	virtual ~t_mouse_window();

	t_screen_point get_hot_spot() const
	{
		return m_hot_spot;
	}
	virtual bool is_contained(t_screen_point point) const;
	void         open();
	void         set_hot_spot(t_screen_point hot_spot)
	{
		m_hot_spot = hot_spot;
	}

protected:
	virtual void add_child(t_window* child);

	t_screen_point m_hot_spot;
}; // SIZE(t_mouse_window, 0xcc)

#endif
