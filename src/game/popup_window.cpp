#include "precompiled.h"

#include "popup_window.h"

#include "va.h"

VA(0x007e6030, 0x66)
t_popup_window::t_popup_window(t_transparency transparency, t_window* parent)
	: t_window(transparency, parent)
{
	m_handling_event = false;
	capture_mouse();
}

VA(0x007e60c0, 0x82)
t_popup_window::t_popup_window(t_screen_point point, t_window* parent)
	: t_window(t_screen_rect(point.x, point.y, point.x, point.y), k_invisible, parent)
{
	m_handling_event = false;
	capture_mouse();
}

// Dead in retail (never called): a popup window that has its size from the start.
t_popup_window::t_popup_window(t_screen_rect const& rect, t_window* parent)
	: t_window(rect, k_transparent, parent)
{
	m_handling_event = false;
	capture_mouse();
}

VA(0x007e6150, 0x2d)
void t_popup_window::on_close()
{
	release_mouse();
	m_window_under_mouse = 0;
}

// Whether the children get the events that happen above them.
bool t_popup_window::children_handle_mouse()
{
	return false;
}

VA(0x007e6180, 0x1be)
void t_popup_window::pass_event(t_event_handler handler, t_mouse_event const& event, bool closes, bool always_passes)
{
	if (m_handling_event)
		return;

	t_counted_ptr<t_window> window = get_child(event.point, false);

	if (window == 0)
	{
		window = get_modal_window();

		t_screen_point point = window->to_client(event.screen_point);

		window = window->get_child(point, false);
	}
	if (closes && (!children_handle_mouse() || window.get() == this || !is_child(window)))
	{
		close(true);
		window = get_mouse_window(event.screen_point);
	}
	if (window != 0 && (children_handle_mouse() || always_passes))
	{
		t_mouse_event window_event = event;

		m_handling_event = true;
		window_event.point = window->to_client(event.screen_point);
		(window->*handler)(window_event);
		m_handling_event = false;
	}
}

VA(0x007e6340, 0x1a)
void t_popup_window::left_button_down(t_mouse_event const& event)
{
	pass_event(&t_window::left_button_down, event, false, false);
}

VA(0x007e6360, 0x1b)
void t_popup_window::left_button_up(t_mouse_event const& event)
{
	pass_event(&t_window::left_button_up, event, true, false);
}

VA(0x007e6380, 0x1b)
void t_popup_window::left_double_click(t_mouse_event const& event)
{
	pass_event(&t_window::left_double_click, event, true, false);
}

VA(0x007e63a0, 0x198)
void t_popup_window::mouse_move(t_mouse_event const& event)
{
	if (m_handling_event)
		return;
	m_handling_event = true;

	t_counted_ptr<t_window> window = get_child(event.point, false);

	if (window == 0)
	{
		window = get_modal_window();

		t_screen_point point = window->to_client(event.screen_point);

		window = window->get_child(point, false);
	}
	if (window != m_window_under_mouse && m_window_under_mouse != 0)
	{
		t_mouse_event window_event = event;

		window_event.point = m_window_under_mouse->to_client(event.screen_point);
		m_window_under_mouse->mouse_leaving(m_window_under_mouse, window, window_event);
	}
	m_window_under_mouse = window;
	if (window != 0)
	{
		t_mouse_event window_event = event;

		window_event.point = window->to_client(event.screen_point);
		// Retail bug: the window gets the event with the point as it lies in this window.
		window->mouse_move(event);
	}
	m_handling_event = false;
}

VA(0x007e6540, 0x1c)
void t_popup_window::right_button_down(t_mouse_event const& event)
{
	pass_event(&t_window::right_button_down, event, true, true);
}

VA(0x007e6560, 0x1b)
void t_popup_window::right_button_up(t_mouse_event const& event)
{
	pass_event(&t_window::right_button_up, event, false, true);
}

VA(0x007e6580, 0x1c)
void t_popup_window::right_double_click(t_mouse_event const& event)
{
	pass_event(&t_window::right_double_click, event, true, true);
}

void t_popup_window::add_child(t_window* child)
{
	t_window::add_child(child);

	t_screen_rect rect = get_screen_rect();

	if (rect.height() == 0)
		rect = child->get_screen_rect();
	else
		rect = get_extent(rect, child->get_screen_rect());
	move_screen_rect(rect, false);
}

VA(0x007e65a0, 0xc0)
void t_popup_window::update_size()
{
	t_window_list::iterator child = get_children_begin();
	t_screen_rect          rect(0, 0, 0, 0);

	if (child == get_children_end())
		return;

	rect = (*child)->get_screen_rect();
	child++;
	while (child != get_children_end())
	{
		rect = get_extent((*child)->get_screen_rect(), rect);
		child++;
	}
	move_screen_rect(rect, false);
}
