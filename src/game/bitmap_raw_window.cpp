#include "precompiled.h"

#include "bitmap_raw_window.h"

#include "abstract_bitmap.h"
#include "bitmap_raw.h"
#include "paint_surface.h"
#include "shared_ptr.h"

#include "va.h"

VA(0x00599ea0, 0xdd)
t_bitmap_raw_window::t_bitmap_raw_window(t_cached_ptr<t_bitmap_raw_16> const& bitmap, t_screen_point point, t_window* parent,
                                         bool use_bitmap_origin)
	: t_window(k_opaque, parent), m_bitmap(bitmap)
{
	if (bitmap == 0)
	{
		init(t_screen_rect(point.x, point.y, point.x, point.y));
		return;
	}

	t_screen_rect rect = bitmap->get_rect();

	if (!use_bitmap_origin)
		rect -= rect.top_left();
	init(rect + point);
}

// Dead in retail (never called):
void t_bitmap_raw_window::set_bitmap(t_bitmap_raw_16 const* bitmap, bool use_bitmap_origin)
{
	t_screen_point point = get_parent()->to_client(get_screen_rect().top_left());

	if (use_bitmap_origin)
	{
		if (m_bitmap != 0)
			point -= m_bitmap->get_rect().top_left();
	}
	else
	{
		if (bitmap != 0)
			point -= bitmap->get_rect().top_left();
	}
	set_bitmap(bitmap, point);
}

void t_bitmap_raw_window::on_bitmap_changed()
{
}

// Dead in retail (never called):
void t_bitmap_raw_window::set_bitmap(t_bitmap_raw_16 const* bitmap, t_screen_point point)
{
	if (bitmap == m_bitmap)
		return;

	t_screen_rect rect;
	bool          was_visible = is_visible();

	set_visible(false);
	m_bitmap = bitmap;
	if (bitmap == 0)
		rect = t_screen_rect(point.x, point.y, point.x, point.y);
	else
	{
		m_transparency = k_opaque;
		rect = bitmap->get_rect() + point;
	}
	on_bitmap_changed();
	move(rect, true);
	set_visible(was_visible);
	get_parent()->update_size();
}

VA(0x00599fa0, 0x40)
bool t_bitmap_raw_window::is_contained(t_screen_point point) const
{
	if (!is_point_in_rect(point, get_client_rect()))
		return false;
	return true;
}

VA(0x00599fe0, 0xe0)
void t_bitmap_raw_window::paint(t_paint_surface& surface)
{
	if (m_bitmap == 0)
		return;

	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_screen_rect                                    window_rect = surface.get_rect();
	t_screen_point                                   point(0, 0);
	t_screen_rect                                    bitmap_rect = m_bitmap->get_rect();
	t_screen_rect                                    rect = window_rect + bitmap_rect.top_left();

	m_bitmap->draw_to(rect, *bitmap, point);
}
