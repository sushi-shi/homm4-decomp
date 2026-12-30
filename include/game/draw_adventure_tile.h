// Draws a tile of the ground: a diamond of 64 by 32 pixels.
//
// On a flat map every column of the diamond keeps its height. The battlefield and the adventure map
// have hills: there the four corners stand at different heights and a column is stretched or
// squeezed between the edges.
#ifndef DRAW_ADVENTURE_TILE_H
#define DRAW_ADVENTURE_TILE_H

#include <assert.h>
#include <vector>

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "quad.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "tile_size.h"

class t_adventure_tile_texture;
class t_transition_mask;

// A tile that several textures are mixed in. It has all pixels of the diamond, column after column.
class t_composite_tile_texture
{
public:
	t_composite_tile_texture();

	u16* get_column_ptr(i32 column)
	{
		return &m_data[get_column_offset(column)];
	}
	u16 const* get_column_ptr(i32 column) const
	{
		return &m_data[get_column_offset(column)];
	}

private:
	typedef i32 const t_column_offset_array[k_adventure_tile_width];

	static i32 get_column_offset(i32 column)
	{
		assert(column >= 0 && column < k_adventure_tile_width);

		static t_column_offset_array& column_offset_array = get_column_offset_array();

		return column_offset_array[column];
	}
	static t_column_offset_array& get_column_offset_array();

	std::vector<u16> m_data;
};

// Which pixels of a tile are covered, one bit for each: a column is a number, its lowest
// bit is the topmost pixel.
class t_composite_transition_mask
{
public:
	t_composite_transition_mask()
	{
		std::fill_n(m_columns, k_adventure_tile_width, 0xffffffffu);
	}

	void           exclude(t_transition_mask const& mask);
	u32& get_column_mask(i32 column)
	{
		assert(column >= 0 && column < k_adventure_tile_width);
		return m_columns[column];
	}
	u32 get_column_mask(i32 column) const
	{
		assert(column >= 0 && column < k_adventure_tile_width);
		return m_columns[column];
	}
	t_composite_transition_mask& operator|=(t_transition_mask const& mask);
	t_composite_transition_mask& operator&=(t_transition_mask const& mask);

private:
	u32 m_columns[k_adventure_tile_width];
};

// Makes a color darker or lighter. The light goes from 0, black, over 0x8000, which leaves the
// color alone, to 0x10000, which doubles it. A light between two of the 32 steps is mixed from
// both, in turns by row and column.
u16 apply_lighting(u16 color, i32 light, bool is_odd_row, bool is_odd_column);

// Draws the columns from the first up to the last, which is left out, of a texture into the tile.
// The variant with a mask draws only the pixels that it covers.
void draw_adventure_tile(t_adventure_tile_texture const& source, u16 const* palette,
                         t_composite_tile_texture& dest, i32 start_column, i32 stop_column);
void draw_adventure_tile(t_adventure_tile_texture const& source, u16 const* palette,
                         t_composite_tile_texture& dest, i32 start_column, i32 stop_column, t_transition_mask const& mask);
void draw_adventure_tile(t_composite_tile_texture const& source, t_composite_tile_texture& dest, i32 start_column,
                         i32 stop_column, t_transition_mask const& mask);

// Draws a tile whose corners stand at the heights, lit by the light at each corner.
void draw_adventure_tile(t_adventure_tile_texture const& source, u16 const* palette,
                         t_abstract_bitmap<u16>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<i32> const& heights, t_quad<i32> const& light);
// The same through a mask, and for a tile that is already mixed. A composite mask
// holds several masks at once.
void draw_adventure_tile(t_adventure_tile_texture const& source, u16 const* palette,
                         t_abstract_bitmap<u16>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<i32> const& heights, t_quad<i32> const& light,
                         t_transition_mask const& mask);
void draw_adventure_tile(t_composite_tile_texture const& source, t_abstract_bitmap<u16>& bitmap,
                         t_screen_point const& pos, t_screen_rect const& clip_rect, t_quad<i32> const& heights,
                         t_quad<i32> const& light, t_transition_mask const& mask);
void draw_adventure_tile(t_composite_tile_texture const& source, t_abstract_bitmap<u16>& bitmap,
                         t_screen_point const& pos, t_screen_rect const& clip_rect, t_quad<i32> const& heights,
                         t_quad<i32> const& light, t_composite_transition_mask const& mask);

// Lays a color over a tile: mixes it into every pixel, half and half. For the views that show where
// one can pass, or a color for each tile.
void shade_adventure_tile(u16 color, t_abstract_bitmap<u16>& bitmap, t_screen_point const& pos,
                          t_screen_rect const& clip_rect, t_quad<i32> const& heights);
// The left or the right half of the tile.
void shade_adventure_tile_half(u16 color, t_abstract_bitmap<u16>& bitmap, t_screen_point const& pos,
                               t_screen_rect const& clip_rect, t_quad<i32> const& heights, bool left);
void shade_adventure_tile_quarter(u16 color, t_abstract_bitmap<u16>& bitmap, t_screen_point const& pos,
                                  t_screen_rect const& clip_rect, t_quad<i32> const& heights, bool left, bool top);

// Fills the tile with one color, or a mask with one opacity.
template <class t_pixel>
void fill_adventure_tile(t_pixel color, t_abstract_bitmap<t_pixel>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<i32> const& heights)
{
	assert(is_normalized(clip_rect));

	i32 left_y = pos.y - heights.left + 16;
	i32 top_y = pos.y - heights.top;
	i32 right_y = pos.y - heights.right + 16;
	i32 bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	draw_rect.left = pos.x;
	draw_rect.top = top_y < left_y ? top_y : left_y;
	draw_rect.right = pos.x + 32;
	draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		i32 start_column = draw_rect.left - pos.x;
		i32 stop_column = draw_rect.right - pos.x;

		for (i32 column = start_column; column < stop_column; column++)
		{
			i32 start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
			i32 stop_y = left_y + (bottom_y - left_y) * column / 32;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top)
			{
				i32 height = stop_y - start_y;

				if (height > 0)
				{
					i32      y = start_y > draw_rect.top ? start_y : draw_rect.top;
					t_pixel* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
					i32      row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					i32      row_count = row_stop - y;

					while (row_count > 0)
					{
						*dest_ptr = color;
						dest_ptr = bitmap.advance_line(dest_ptr);
						row_count--;
					}
				}
			}
		}
	}

	draw_rect.left = pos.x + 32;
	draw_rect.top = top_y < right_y ? top_y : right_y;
	draw_rect.right = pos.x + 64;
	draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		i32 start_column = draw_rect.left - pos.x - 32;
		i32 stop_column = draw_rect.right - pos.x - 32;

		for (i32 column = start_column; column < stop_column; column++)
		{
			i32 start_y = top_y + (right_y - top_y) * column / 32;
			i32 stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top)
			{
				i32 height = stop_y - start_y;

				if (height > 0)
				{
					i32      y = start_y > draw_rect.top ? start_y : draw_rect.top;
					t_pixel* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
					i32      row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					i32      row_count = row_stop - y;

					while (row_count > 0)
					{
						*dest_ptr = color;
						dest_ptr = bitmap.advance_line(dest_ptr);
						row_count--;
					}
				}
			}
		}
	}
}

// Mixes a mask of 4 bits into the tile: the opacity where the mask is full, the
// background where it is empty.
void fill_adventure_tile_alpha_mask(u8 alpha, u8 background, t_abstract_bitmap<u8>& bitmap,
                                    t_screen_point const& pos, t_screen_rect const& clip_rect,
                                    t_quad<i32> const& heights, t_transition_mask const& mask);
// The same over what is there.
void compose_adventure_tile_alpha_mask(u8 alpha, t_abstract_bitmap<u8>& bitmap,
                                       t_screen_point const& pos, t_screen_rect const& clip_rect,
                                       t_quad<i32> const& heights, t_transition_mask const& mask);

#endif
