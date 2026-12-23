#include "precompiled.h"

#include "bitmap_layer_window.h"

#include "abstract_bitmap.h"
#include "bitmap_layer.h"
#include "paint_surface.h"
#include "shared_ptr.h"

#include "va.h"

VA(0x00597e50, 0xfb)
t_bitmap_layer_window::t_bitmap_layer_window(t_bitmap_layer const* bitmap, t_screen_point point, t_window* parent, bool use_layer_origin)
	: t_window(k_opaque, parent), m_bitmap(bitmap)
{
	if (bitmap == 0)
	{
		init(t_screen_rect(point.x, point.y, point.x, point.y));
		return;
	}
	if (bitmap->get_alpha_depth() > 0)
		m_transparency = k_transparent;

	t_screen_rect rect = bitmap->get_rect();

	if (!use_layer_origin)
		rect -= rect.top_left();
	init(rect + point);
}

VA(0x00597f50, 0xb0)
void t_bitmap_layer_window::set_bitmap(t_bitmap_layer const* bitmap, bool use_layer_origin)
{
	t_screen_point point = get_parent()->to_client(get_screen_rect().top_left());

	if (use_layer_origin)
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

void t_bitmap_layer_window::on_bitmap_changed()
{
}

VA(0x00598000, 0xcf)
void t_bitmap_layer_window::set_bitmap(t_bitmap_layer const* bitmap, t_screen_point point)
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
		if (bitmap->get_alpha_depth() > 0)
			m_transparency = k_transparent;
		else
			m_transparency = k_opaque;
		rect = bitmap->get_rect() + point;
	}
	on_bitmap_changed();
	move(rect, true);
	set_visible(was_visible);
	get_parent()->update_size();
}

VA(0x005980d0, 0x9e)
bool t_bitmap_layer_window::is_contained(t_screen_point point) const
{
	if (!is_point_in_rect(point, get_client_rect()))
		return false;
	if (m_transparency == k_opaque)
		return true;
	if (m_bitmap == 0)
		return false;
	return m_bitmap->contains(point + m_bitmap->get_rect().top_left());
}

VA(0x00598170, 0x110)
void t_bitmap_layer_window::paint(t_paint_surface& surface)
{
	if (m_bitmap == 0)
		return;

	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_screen_rect                                    window_rect = surface.get_rect();
	t_screen_point                                   point(0, 0);
	t_screen_rect                                    layer_rect = m_bitmap->get_rect();
	t_screen_rect                                    rect = window_rect + layer_rect.top_left();

	m_bitmap->draw_to(rect, *bitmap, point);
}
