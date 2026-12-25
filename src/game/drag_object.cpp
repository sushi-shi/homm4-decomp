#include "precompiled.h"

#include "drag_object.h"

t_drag_object::t_drag_object(t_screen_point hot_spot)
	: t_mouse_window(hot_spot)
{
}

void t_drag_object::accepted(t_window* window)
{
}
