// Sizes on the battlefield.
//
// Evidence: 84 units of the battlefield store these five pairs one after the other, behind k_tile_size. The
// names are ours. get_edge_distance (0x005F44A0) shows the half cell; what the other three measure is not known yet.
#ifndef BATTLEFIELD_SIZE_H
#define BATTLEFIELD_SIZE_H

#include "map_point_2d.h"
#include "screen_point.h"
#include "tile_size.h"

int const k_battlefield_width = 1180;
int const k_battlefield_height = 1024;
int const k_combat_tile_height = 16;

static t_screen_point const k_battlefield_size(k_battlefield_width, k_battlefield_height);
static t_screen_point const k_unknown_battlefield_size_1(64, 32);
static t_screen_point const k_unknown_battlefield_size_2(32, 16);
static t_map_point_2d const k_half_battlefield_cell(8, 8); // in parts of a cell, 16 for each
static t_screen_point const k_unknown_battlefield_size_4(2, 1);

inline t_map_point_2d get_cell_center(t_map_point_2d const& position)
{
	return (position << 4) + k_half_battlefield_cell;
}

inline t_map_point_2d get_cell(t_map_point_2d const& position)
{
	return position >> 4;
}

#endif
