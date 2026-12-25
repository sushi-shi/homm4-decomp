// What a window learns about the mouse.
#ifndef MOUSE_EVENT_H
#define MOUSE_EVENT_H

#include "screen_point.h"

struct t_mouse_event
{
	t_screen_point point; // in the window that gets the event
	t_screen_point screen_point;
	bool           left_button;
	bool           middle_button;
	bool           right_button;
	bool           control_key;
	bool           shift_key;
};

#endif
