#include "precompiled.h"

#include "bitmap_group_window.h"

#include "abstract_bitmap.h"
#include "bitmap_group.h"
#include "paint_surface.h"
#include "shared_ptr.h"

#include <assert.h>

VA(0x0058fef0, 0x13a)
t_bitmap_group_window::t_bitmap_group_window(t_cached_ptr<t_bitmap_group> const& bitmaps, t_screen_point point, int frame,
                                             t_window* parent)
	: t_window(k_opaque, parent), m_bitmaps(bitmaps)
{
	t_screen_rect rect = m_bitmaps->get_rect();

	if (bitmaps->get_alpha_depth() > 0)
		m_transparency = k_transparent;
	m_bitmap = &(*bitmaps)[frame];
	m_frame = frame;
	m_origin = rect.top_left();
	init(rect + point);
}

VA(0x00590050, 0x139)
t_bitmap_group_window::t_bitmap_group_window(t_cached_ptr<t_bitmap_group> const& bitmaps, t_screen_point point,
                                             std::string const& frame_name, t_window* parent)
	: t_window(k_opaque, parent), m_bitmaps(bitmaps)
{
	t_screen_rect            rect = m_bitmaps->get_rect();
	t_bitmap_group::iterator layer;

	if (bitmaps->get_alpha_depth() > 0)
		m_transparency = k_transparent;
	layer = bitmaps->find_iterator(frame_name);
	m_bitmap = layer->get();
	m_frame = layer - bitmaps->begin();
	m_origin = rect.top_left();
	init(rect + point);
}

VA(0x00590190, 0x2b)
int t_bitmap_group_window::get_frame_count() const
{
	return m_bitmaps->size();
}

VA(0x005901c0, 0x6d)
bool t_bitmap_group_window::is_contained(t_screen_point point) const
{
	if (!is_point_in_rect(point, get_client_rect()))
		return false;
	if (m_transparency == k_opaque)
		return true;
	return m_bitmap->contains(point + m_origin);
}

VA(0x00590230, 0xf4)
void t_bitmap_group_window::paint(t_paint_surface& surface)
{
	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_screen_rect                                    window_rect = surface.get_rect();
	t_screen_point                                   point(0, 0);
	t_screen_rect                                    rect = window_rect + m_origin;

	m_bitmap->draw_to(rect, *bitmap, point);
}

// Dead in retail (never called).
void t_bitmap_group_window::set_bitmaps(t_cached_ptr<t_bitmap_group> const& bitmaps, int frame)
{
	bool           was_visible = is_visible();
	t_screen_rect  rect = bitmaps->get_rect();
	t_screen_point point;

	set_visible(false);
	m_transparency = k_opaque;
	if (bitmaps->get_alpha_depth() > 0)
		m_transparency = k_transparent;
	m_bitmaps = bitmaps;
	m_bitmap = bitmaps->begin()[frame].get();
	m_frame = frame;
	point = get_screen_rect().top_left();

	// Chosen for the match, not proven: the debug build copies the point here; the name is ours.
	t_screen_point position = point;

	m_origin = rect.top_left();
	rect = get_parent()->to_client(rect + position);
	move(rect);
	set_visible(was_visible);
	get_parent()->update_size();
}

VA(0x00590330, 0xc5)
void t_bitmap_group_window::set_frame(int frame)
{
	if (frame == m_frame)
		return;
	assert(frame < m_bitmaps->size());
	invalidate(m_bitmap->get_rect() - m_origin);
	m_frame = frame;
	m_bitmap = m_bitmaps->begin()[frame].get();
	invalidate(m_bitmap->get_rect() - m_origin);
}

VA(0x00590400, 0xf9)
void t_bitmap_group_window::set_frame(std::string const& frame_name)
{
	t_bitmap_group::iterator layer = m_bitmaps->find_iterator(frame_name);

	if (layer == m_bitmaps->end())
		return;
	set_frame(layer - m_bitmaps->begin());
}

VA(0x00590500, 0xa9)
void t_bitmap_group_window::set_size_from_frame()
{
	t_screen_rect  rect = m_bitmap->get_rect();
	t_screen_point point = get_screen_rect().top_left();

	point += rect.top_left() - m_origin;
	m_origin = rect.top_left();
	rect -= m_origin;
	rect += point;
	move_screen_rect(rect, true);
}
