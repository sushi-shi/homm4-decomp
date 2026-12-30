// Sizes on the battlefield.
//
// Evidence: 84 units of the battlefield store these five pairs one after the other, behind
// k_tile_size. The names are ours. get_edge_distance (0x005f44a0) shows the half cell.
// Nothing reads the other three. They are named after what has these measures: the ground has
// tiles of 64 to 32 (the constructor of t_battlefield_terrain_map), each of them two cells
// long and wide; raw_cell_hit_test takes 32 to 16 for a cell, and subcell_to_screen_point a
// height of 1 for its sixteenth.
#ifndef BATTLEFIELD_SIZE_H
#define BATTLEFIELD_SIZE_H

#include "map_point_2d.h"
#include "screen_point.h"
#include "tile_size.h"

// A tile of the ground with its four cells. The rows go on to the lower left, the columns to the
// lower right, and a cell has 16 x 16 parts:
//
//            /\             a tile    64 x 32 pixels
//           /  \            a cell    32 x 16
//          /\  /\           a part     2 x 1
//         /  \/  \          in the largest view
//         \  /\  /
//          \/  \/
//           \  /
//            \/
int const k_battlefield_width = 1180; // of the part that one sees, in pixels of the largest view
int const k_battlefield_height = 1024;
int const k_combat_tile_height = 16; // of a cell, which is twice as wide
int const k_subcell_shift = 4;       // a cell has 16 parts in each direction, and positions count these

static t_screen_point const k_battlefield_size(k_battlefield_width, k_battlefield_height);
static t_screen_point const k_battlefield_tile_size(64, 32); // Dead in retail (never used)
static t_screen_point const k_battlefield_cell_size(32, 16); // Dead in retail (never used)
static t_map_point_2d const k_half_battlefield_cell(8, 8); // in parts of a cell
static t_screen_point const k_battlefield_subcell_size(2, 1); // Dead in retail (never used)

inline t_map_point_2d get_cell_center(t_map_point_2d const& position)
{
	return (position << k_subcell_shift) + k_half_battlefield_cell;
}

inline t_map_point_2d get_cell(t_map_point_2d const& position)
{
	return position >> k_subcell_shift;
}

#endif
