#include "precompiled.h"

#include "adventure_treasure_map.h"

#include "adventure_frame.h"
#include "convert_16_bit.h"
#include "dib_section.h"
#include "paint_surface.h"
#include "path_arrow.h"
#include "tile_size.h"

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
void t_adventure_treasure_map::draw_grayscale()
{
	t_screen_rect                                    rect = m_back_buffer->get_rect();
	t_shared_ptr<t_abstract_bitmap<u16> > source = m_back_buffer;
	t_shared_ptr<t_abstract_bitmap<u16> > dest = m_gray_buffer;
	i32                                              skip = source->get_pitch() - rect.width() * sizeof(u16);
	u16 const*                            source_ptr = source->get_data_ptr();
	u16*                                  dest_ptr = dest->get_data_ptr();

	for (i32 y = 0; y < rect.height(); y++)
	{
		for (i32 x = 0; x < rect.width(); x++)
		{
			i32 red = red_channel(*source_ptr);
			i32 green = green_channel(*source_ptr);
			i32 blue = blue_channel(*source_ptr);
			i32 gray = (red + green + blue) / 3;

			*dest_ptr = convert_to_16_bit(gray, gray, gray);
			dest_ptr++;
			source_ptr++;
		}
		source_ptr = source->byte_increment(source_ptr, skip);
		dest_ptr = dest->byte_increment(dest_ptr, skip);
	}
}

void t_adventure_treasure_map::paint(t_paint_surface& surface)
{
	t_screen_rect rect = m_back_buffer->get_rect();

	surface.draw_direct(t_screen_point(0, 0), *m_gray_buffer, rect);
}

t_shared_ptr<t_abstract_bitmap<u16> > t_adventure_treasure_map::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<u16>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	m_gray_buffer = new t_dib_section<u16>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

void t_adventure_treasure_map::on_rects_dirtied(std::vector<t_screen_rect> const& rects)
{
	for (i32 i = 0; i < rects.size(); i++)
	{
		update(rects[i]);
		invalidate(rects[i]);
	}
}

void t_adventure_treasure_map::on_view_moved(i32 level, t_screen_point const& pos, t_screen_point const& size)
{
}

void t_adventure_treasure_map::on_close()
{
	m_marker->destroy();
}

void t_adventure_treasure_map::left_button_up(t_mouse_event const& event)
{
}
