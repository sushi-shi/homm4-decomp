// A window with a frame that the user can move with the mouse.
#ifndef DIALOG_BOX_H
#define DIALOG_BOX_H

#include "window_background.h"

class t_dialog_box : public t_window_background
{
public:
	explicit t_dialog_box(t_window* parent);
	t_dialog_box(t_screen_rect const& rect, t_window* parent);

	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);

private:
	void drag(t_screen_point point);

	bool           m_is_dragging;
	t_screen_point m_drag_point;
}; // SIZE(t_dialog_box, 0xf8)

#endif
