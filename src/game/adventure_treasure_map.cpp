#include "precompiled.h"

#include "adventure_treasure_map.h"

#include "adventure_frame.h"
#include "convert_16_bit.h"
#include "dib_section.h"
#include "paint_surface.h"
#include "path_arrow.h"
#include "tile_size.h"

#include "va.h"

VA(0x0050a790, 0x136)
t_adventure_treasure_map::t_adventure_treasure_map(t_screen_rect const& rect, t_adventure_frame* frame, t_window* parent,
                                                   t_level_map_point_2d point)
	: t_adventure_map_window_base(rect, frame, parent)
{
	init(rect);
	frame->set_view_level(point.level);
	set_view_level(point.level);
	t_map_renderer::move_view(t_screen_point(0, 0), t_screen_point(get_width(), get_height()));

	t_adventure_map* map = frame->get_map();
	t_adv_map_point  position = t_adv_map_point(point, true);

	// the sign at the end of a way
	m_marker = new t_path_arrow(k_direction_count, k_direction_count, k_path_arrow_green);
	m_marker->place(*map, position);
	draw_grayscale();
}

// Makes the gray picture from the one of the map.
VA(0x0050a9e0, 0x239)
void t_adventure_treasure_map::draw_grayscale()
{
	t_screen_rect                                    rect = m_back_buffer->get_rect();
	t_shared_ptr<t_abstract_bitmap<unsigned short> > source = m_back_buffer;
	t_shared_ptr<t_abstract_bitmap<unsigned short> > dest = m_gray_buffer;
	int                                              skip = source->get_pitch() - rect.width() * sizeof(unsigned short);
	unsigned short const*                            source_ptr = source->get_data_ptr();
	unsigned short*                                  dest_ptr = dest->get_data_ptr();

	for (int y = 0; y < rect.height(); y++)
	{
		for (int x = 0; x < rect.width(); x++)
		{
			int red = red_channel(*source_ptr);
			int green = green_channel(*source_ptr);
			int blue = blue_channel(*source_ptr);
			int gray = (red + green + blue) / 3;

			*dest_ptr = convert_to_16_bit(gray, gray, gray);
			dest_ptr++;
			source_ptr++;
		}
		source_ptr = source->byte_increment(source_ptr, skip);
		dest_ptr = dest->byte_increment(dest_ptr, skip);
	}
}

VA(0x0050ac20, 0x4d)
void t_adventure_treasure_map::paint(t_paint_surface& surface)
{
	t_screen_rect rect = m_back_buffer->get_rect();

	surface.draw_direct(t_screen_point(0, 0), *m_gray_buffer, rect);
}

VA(0x0050ac70, 0x2b6)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_adventure_treasure_map::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<unsigned short>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	m_gray_buffer = new t_dib_section<unsigned short>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

VA(0x0050af30, 0x4c)
void t_adventure_treasure_map::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
	for (int i = 0; i < rects.size(); i++)
	{
		update(rects[i]);
		invalidate(rects[i]);
	}
}

VA(0x0050af80, 0x3)
void t_adventure_treasure_map::on_view_moved(int level, t_screen_point const& pos, t_screen_point const& size)
{
}

VA(0x0050af90, 0xb)
void t_adventure_treasure_map::on_close()
{
	m_marker->destroy();
}

void t_adventure_treasure_map::left_button_up(t_mouse_event const& event)
{
}
