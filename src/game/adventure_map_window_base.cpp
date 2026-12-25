#include "precompiled.h"

#include "adventure_map_window.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "convert_16_bit.h"
#include "dib_section.h"

#include "va.h"

int const k_border_size = 50;      // so much of what lies outside of the map can be seen
int const k_top_border_size = 305; // mountains reach into it

VA(0x004f8e50, 0xa2)
t_adventure_map_window_base::t_adventure_map_window_base(t_screen_rect const& rect, t_adventure_frame* frame, t_window* parent)
	: t_window(k_opaque, parent), t_map_renderer(*frame->get_map()), m_frame(frame), m_adventure_map(frame->get_map())
{
}

VA(0x004f8f20, 0x11)
t_adventure_map& t_adventure_map_window_base::get_map()
{
	return *m_adventure_map;
}

// Evidence: folded with the one above.
t_adventure_map const& t_adventure_map_window_base::get_map() const
{
	return *m_adventure_map;
}

VA(0x004f8f40, 0xa6)
void t_adventure_map_window_base::move_view(t_screen_point point)
{
	t_screen_point size = get_view_size();
	t_screen_point map_size = m_adventure_map->get_view_size();

	if (point.x < -k_border_size)
		point.x = -k_border_size;
	if (point.y < -k_top_border_size)
		point.y = -k_top_border_size;
	if (point.x + size.x > map_size.x + k_border_size)
		point.x = map_size.x - size.x + k_border_size;
	if (point.y + size.y > map_size.y + k_border_size)
		point.y = map_size.y - size.y + k_border_size;
	t_map_renderer::move_view(point);
}

VA(0x004f8ff0, 0x65)
void t_adventure_map_window_base::center_view(t_screen_point point)
{
	t_screen_point size = get_view_size();

	point -= size / 2;
	move_view(point);
	m_frame->set_view_level(get_view_level());
}

VA(0x004f9060, 0xd4)
void t_adventure_map_window_base::center_view(t_level_map_point_2d const& point)
{
	t_screen_point screen_point = m_adventure_map->get_screen_point(point);

	screen_point.y -= m_adventure_map->get_tile_vertex(point).get_height();
	center_view(screen_point);
	m_frame->set_view_level(point.level);
}

// Evidence: folded with other empty functions.
void t_adventure_map_window_base::paint(t_paint_surface& surface)
{
}

VA(0x004f9140, 0x1b1)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_adventure_map_window_base::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<unsigned short>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

// Evidence: this and the next are folded with other empty functions.
void t_adventure_map_window_base::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
}

void t_adventure_map_window_base::on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size)
{
}
