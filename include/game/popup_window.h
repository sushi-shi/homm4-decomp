// A window that lies above all others and closes when the user clicks outside.
#ifndef POPUP_WINDOW_H
#define POPUP_WINDOW_H

#include "counted_ptr.h"
#include "mouse_event.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window.h"

class t_popup_window : public t_window
{
public:
	t_popup_window(t_screen_point point, t_window* parent);
	t_popup_window(t_screen_rect const& rect, t_window* parent);

	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void left_double_click(t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);
	virtual void on_close();
	virtual void right_button_down(t_mouse_event const& event);
	virtual void right_button_up(t_mouse_event const& event);
	virtual void right_double_click(t_mouse_event const& event);
	virtual void update_size();

protected:
	typedef void (t_window::*t_event_handler)(t_mouse_event const& event);

	t_popup_window(t_transparency transparency, t_window* parent);

	virtual void add_child(t_window* child);
	virtual bool children_handle_mouse();
	void         pass_event(t_event_handler handler, t_mouse_event const& event, bool closes, bool always_passes);

	bool                    m_handling_event;
	t_counted_ptr<t_window> m_window_under_mouse;
}; // SIZE(t_popup_window, 0xcc)

#endif
