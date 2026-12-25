// The small map beside the view of the adventure map.
#include "precompiled.h"

#include "mini_map_window.h"

#include "abstract_adventure_map.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_tile.h"
#include "convert_16_bit.h"
#include "main_window.h"
#include "mouse_event.h"
#include "paint_surface.h"
#include "va.h"

// Dead in retail (never called).
t_mini_map_window::t_mini_map_window(t_abstract_adventure_map const& adventure_map, t_screen_rect const& rect,
                                     t_adventure_map_window* adventure_map_window, t_window* parent)
	: t_window(k_opaque, parent), t_mini_map_renderer(adventure_map, adventure_map_window->get_frame()->get_team_view()),
	  m_adventure_map_window(adventure_map_window)
{
	init(rect);
	set_viewport_rect(t_screen_rect(adventure_map_window->get_view_pos(), adventure_map_window->get_view_size()));
	resize(rect.size());
	m_is_dragging = false;
}

VA(0x007a2140, 0x113)
t_mini_map_window::t_mini_map_window(t_abstract_adventure_map const& adventure_map, t_screen_rect const& rect,
                                     t_adventure_map_window* adventure_map_window, t_window* parent, int team)
	: t_window(k_opaque, parent), t_mini_map_renderer(adventure_map, team), m_adventure_map_window(adventure_map_window)
{
	init(rect);
	set_viewport_rect(t_screen_rect(adventure_map_window->get_view_pos(), adventure_map_window->get_view_size()));
	resize(rect.size());
	m_is_dragging = false;
}

VA(0x007a2260, 0x8d)
void t_mini_map_window::paint(t_paint_surface& surface)
{
	update(surface.get_rect());
	surface.draw_direct(t_screen_point(0, 0), *m_back_buffer, m_back_buffer->get_rect());
}

VA(0x007a22f0, 0x1b1)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_mini_map_window::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<unsigned short>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

VA(0x007a24b0, 0x13)
void t_mini_map_window::on_rect_dirtied(t_screen_rect const& rect)
{
	invalidate(rect);
}

void t_mini_map_window::on_size_change(t_screen_rect const& rect)
{
	resize(rect.size());
}

void t_mini_map_window::on_view_level_changed(int level)
{
}

void t_mini_map_window::on_view_resized(t_screen_point const& size)
{
}

VA(0x007a24d0, 0xc4)
void t_mini_map_window::center_view(t_screen_point point)
{
	if (!m_is_dragging)
		return;

	t_screen_point map_view_size = get_adventure_map().get_view_size();
	t_screen_point mini_view_size = get_view_size();

	point.x = point.x * map_view_size.x / mini_view_size.x;
	point.y = point.y * map_view_size.y / mini_view_size.y;
	m_adventure_map_window->center_view(point);
	set_viewport_rect(t_screen_rect(m_adventure_map_window->get_view_pos(), m_adventure_map_window->get_view_size()));
}

VA(0x007a25a0, 0x13)
void t_mini_map_window::resize_view(t_screen_rect const& rect)
{
	set_viewport_rect(rect);
}

VA(0x007a25c0, 0x1a)
void t_mini_map_window::left_button_down(t_mouse_event const& event)
{
	m_is_dragging = true;
	center_view(event.point);
}

VA(0x007a25e0, 0xa)
void t_mini_map_window::left_button_up(t_mouse_event const& event)
{
	m_is_dragging = false;
}

VA(0x007a25f0, 0x56)
void t_mini_map_window::mouse_move(t_mouse_event const& event)
{
	if (!event.left_button)
	{
		m_is_dragging = false;
		return;
	}
	// An old event: the mouse is somewhere else by now.
	if (event.point != get_mouse_position(this))
		return;
	center_view(event.point);
}
