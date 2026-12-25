#include "precompiled.h"

#include "draw_terrain.h"

#include "va.h"

// Draws the two upper edges of a tile in black. The corners of the tile lie
// higher by their elevations.
//
//          top
//         .   .        The tile is 64 pixels wide; its left and right corners lie 16 pixels
//      .         .     below the top one when the ground is flat.
//  left           right
//
VA(0x00711000, 0xb4)
void draw_terrain_details::draw_grid(t_quad<int> const& elevations, t_abstract_bitmap<unsigned short>& dest,
                                     t_screen_point const& pos, t_screen_rect const& draw_rect)
{
	int left_y = pos.y - elevations.left + k_adventure_tile_width / 4;
	int top_y = pos.y - elevations.top;
	int right_y = pos.y - elevations.right + k_adventure_tile_width / 4;
	int start_x = draw_rect.left;

	if (start_x < pos.x)
		start_x = pos.x;

	int stop_x = draw_rect.right;

	if (stop_x > pos.x + k_adventure_tile_width)
		stop_x = pos.x + k_adventure_tile_width;

	for (int x = start_x; x < stop_x; x++)
	{
		int y = x < pos.x + k_adventure_tile_width / 2
		            ? (left_y - top_y) * (pos.x - x + k_adventure_tile_width / 2 - 1) / (k_adventure_tile_width / 2) + top_y
		            : (right_y - top_y) * (x - pos.x - k_adventure_tile_width / 2) / (k_adventure_tile_width / 2) + top_y;

		if (y < draw_rect.top)
			continue;
		if (y < draw_rect.bottom)
			dest.advance_line(dest.get_data_ptr(), y)[x] = 0;
	}
}
