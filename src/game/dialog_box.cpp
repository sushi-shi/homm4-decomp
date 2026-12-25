#include "precompiled.h"

#include "dialog_box.h"

#include "dialog_box_cache.h"
#include "main_window.h"
#include "mouse_event.h"

static t_dialog_box_cache dialog_box_cache("dialog.generic");

t_dialog_box::t_dialog_box(t_window* parent)
	: t_window_background(dialog_box_cache.get(), parent)
{
	m_is_dragging = false;
}

// Never called.
t_dialog_box::t_dialog_box(t_screen_rect const& rect, t_window* parent)
	: t_window_background(dialog_box_cache.get(), rect, parent)
{
	m_is_dragging = false;
}

void t_dialog_box::left_button_down(t_mouse_event const& event)
{
	if (capture_mouse())
	{
		m_is_dragging = true;
		m_drag_point = event.screen_point;
	}
}

void t_dialog_box::drag(t_screen_point point)
{
	t_screen_point distance = point - m_drag_point;
	t_screen_rect  rect = get_parent()->to_client(get_screen_rect());
	t_screen_rect  parent_rect = get_parent()->get_client_rect();

	m_drag_point = point;
	rect += distance;
	if (!parent_rect.contains(rect))
		return;
	move(rect);
}

void t_dialog_box::left_button_up(t_mouse_event const& event)
{
	if (m_is_dragging)
	{
		drag(event.screen_point);
		release_mouse();
		m_is_dragging = false;
	}
}

void t_dialog_box::mouse_move(t_mouse_event const& event)
{
	if (!m_is_dragging)
		return;
	if (!event.left_button)
	{
		drag(event.screen_point);
		release_mouse();
		m_is_dragging = false;
		return;
	}
	// Skips the events that are too old.
	if (get_mouse_position(this) != event.point)
		return;
	drag(event.screen_point);
}
