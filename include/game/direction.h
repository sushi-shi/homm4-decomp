// The eight directions of the maps, clockwise on the screen.
//
// The number of each and its step as (row, column). Rows run down to the left and columns down to
// the right, so an even direction goes over an edge of the tile, half a tile across and half a tile
// up or down, and an odd one over a corner, a whole tile straight on:
//
//                        7 north (-1, -1)
//                               /\
//     6 northwest (0, -1)      /  \      0 northeast (-1, 0)
//                             /    \
//     5 west (1, -1)         <      >    1 east (-1, 1)
//                             \    /
//     4 southwest (1, 0)       \  /      2 southeast (0, 1)
//                               \/
//                        3 south (1, 1)
#ifndef DIRECTION_H
#define DIRECTION_H

#include <string>

#include "fixed_ints.h"

struct t_map_point_2d;

enum t_direction : i32
{
	k_direction_northeast,
	k_direction_east,
	k_direction_southeast,
	k_direction_south,
	k_direction_southwest,
	k_direction_west,
	k_direction_northwest,
	k_direction_north,

	k_direction_count
};

std::string const&    get_direction_name(t_direction direction);
t_map_point_2d const& get_direction_offset(t_direction direction); // to the next cell

t_map_point_2d const* get_direction_offsets(); // of all directions

inline t_direction opposite(t_direction direction)
{
	return t_direction((direction - 4) & 7);
}

inline t_direction clockwise(t_direction direction, i32 steps)
{
	return t_direction((direction + steps) & 7);
}

inline t_direction counter_clockwise(t_direction direction, i32 steps)
{
	return t_direction((direction - steps) & 7);
}

#endif
