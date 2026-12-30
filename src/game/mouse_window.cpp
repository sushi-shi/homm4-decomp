#include "precompiled.h"

#include "mouse_window.h"

t_mouse_window::t_mouse_window(t_screen_point hot_spot)
	: t_window(k_invisible, NULL)
{
	m_hot_spot = hot_spot;
	set_cursor(NULL);
}

t_mouse_window::~t_mouse_window()
{
}

// The mouse never points at its own cursor.
bool t_mouse_window::is_contained(t_screen_point point) const
{
	return false;
}

void t_mouse_window::open()
{
	t_window::open(get_screen_rect(), get_main_window());
}

// Grows with its children.
void t_mouse_window::add_child(t_window* child)
{
	t_window::add_child(child);

	t_screen_rect rect = get_screen_rect();

	if (rect.height() == 0)
		rect = child->get_screen_rect();
	else
		rect = get_extent(rect, child->get_screen_rect());
	move_screen_rect(rect, false);
}
