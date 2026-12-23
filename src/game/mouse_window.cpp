#include "precompiled.h"

#include "mouse_window.h"

#include "va.h"

VA(0x007a3650, 0x7b)
t_mouse_window::t_mouse_window(t_screen_point hot_spot)
	: t_window(k_invisible, 0)
{
	m_hot_spot = hot_spot;
	set_cursor(0, true);
}

VA(0x007a36f0, 0xb)
t_mouse_window::~t_mouse_window()
{
}

// The mouse never points at its own cursor.
//
// Evidence: folded with t_creature_stack::set_spell at 0x00652640.
bool t_mouse_window::is_contained(t_screen_point point) const
{
	return false;
}

VA(0x007a3700, 0x19)
void t_mouse_window::open()
{
	t_window::open(get_screen_rect(), get_main_window());
}

// Grows with its children.
//
// Evidence: folded with t_popup_window::add_child at 0x0088cac0.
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
