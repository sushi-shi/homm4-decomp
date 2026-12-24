// Draws a tile of the ground: a diamond of 64 by 32 pixels.
//
// On a flat map every column of the diamond keeps its height. The battlefield and the adventure map have hills: there the
// four corners stand at different heights and a column is stretched or squeezed between the edges.
#ifndef DRAW_ADVENTURE_TILE_H
#define DRAW_ADVENTURE_TILE_H

#include <assert.h>
#include <vector>

#include "abstract_bitmap.h"
#include "metatile_texture.h"
#include "quad.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "transition_mask.h"
#include "va.h"

// A tile that several textures are mixed in. It has all pixels of the diamond, column after column.
class t_composite_tile_texture
{
public:
	t_composite_tile_texture();

	unsigned short* get_column_ptr(int column)
	{
		return &m_data[get_column_offset(column)];
	}
	unsigned short const* get_column_ptr(int column) const
	{
		return &m_data[get_column_offset(column)];
	}

private:
	typedef int const t_column_offset_array[k_adventure_tile_width];

	static int get_column_offset(int column)
	{
		DATA(0x00ad3fe4) static t_column_offset_array& column_offset_array = get_column_offset_array();

		assert(column >= 0 && column < k_adventure_tile_width);
		return column_offset_array[column];
	}
	static t_column_offset_array& get_column_offset_array();

	std::vector<unsigned short> m_data;
};

// Which pixels of a tile are covered, one bit for each: a column is a number, its lowest bit is the topmost pixel.
class t_composite_transition_mask
{
public:
	t_composite_transition_mask()
	{
		std::fill_n(m_columns, k_adventure_tile_width, 0);
	}

	void exclude(t_transition_mask const& mask);
	unsigned long& get_column_mask(int column)
	{
		assert(column >= 0 && column < k_adventure_tile_width);
		return m_columns[column];
	}
	unsigned long get_column_mask(int column) const
	{
		assert(column >= 0 && column < k_adventure_tile_width);
		return m_columns[column];
	}
	t_composite_transition_mask& operator|=(t_transition_mask const& mask);
	t_composite_transition_mask& operator&=(t_transition_mask const& mask);

private:
	unsigned long m_columns[k_adventure_tile_width];
};

// Makes a color darker or lighter. The light goes from 0, black, over 0x8000, which leaves the color alone, to 0x10000, which
// doubles it. A light between two of the 32 steps is mixed from both, in turns by row and column.
unsigned short apply_lighting(unsigned short color, int light, bool is_odd_row, bool is_odd_column);

// Draws the columns from the first up to the last, which is left out, of a texture into the tile. The variant with a mask
// draws only the pixels that it covers.
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_composite_tile_texture& dest, int start_column, int stop_column);
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_composite_tile_texture& dest, int start_column, int stop_column, t_transition_mask const& mask);
void draw_adventure_tile(t_composite_tile_texture const& source, t_composite_tile_texture& dest, int start_column,
                         int stop_column, t_transition_mask const& mask);

// Draws a tile whose corners stand at the heights, lit by the light at each corner.
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<int> const& heights, t_quad<int> const& light);
// The same through a mask, and for a tile that is already mixed. A composite mask holds several masks at once.
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<int> const& heights, t_quad<int> const& light,
                         t_transition_mask const& mask);
void draw_adventure_tile(t_composite_tile_texture const& source, t_abstract_bitmap<unsigned short>& bitmap,
                         t_screen_point const& pos, t_screen_rect const& clip_rect, t_quad<int> const& heights,
                         t_quad<int> const& light, t_transition_mask const& mask);
void draw_adventure_tile(t_composite_tile_texture const& source, t_abstract_bitmap<unsigned short>& bitmap,
                         t_screen_point const& pos, t_screen_rect const& clip_rect, t_quad<int> const& heights,
                         t_quad<int> const& light, t_composite_transition_mask const& mask);

// Darkens a tile that lies under the shroud: mixes the color into every pixel, half and half.
void shade_adventure_tile(unsigned short color, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                          t_screen_rect const& clip_rect, t_quad<int> const& heights);
// The left or the right half of the tile.
void shade_adventure_tile_half(unsigned short color, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                               t_screen_rect const& clip_rect, t_quad<int> const& heights, bool left);
void shade_adventure_tile_quarter(unsigned short color, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                                  t_screen_rect const& clip_rect, t_quad<int> const& heights, bool left, bool top);

#endif
