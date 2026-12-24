// The eight directions of the maps, clockwise on the screen.
#ifndef DIRECTION_H
#define DIRECTION_H

#include <string>

struct t_map_point_2d;

enum t_direction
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

struct t_map_point_2d;

std::string const&    get_direction_name(t_direction direction);
t_map_point_2d const& get_direction_offset(t_direction direction); // to the next cell
t_map_point_2d const* get_direction_offsets();                      // of all directions

inline t_direction opposite(t_direction direction)
{
	return t_direction((direction - 4) & 7);
}

inline t_direction clockwise(t_direction direction, int steps)
{
	return t_direction((direction + steps) & 7);
}

inline t_direction counter_clockwise(t_direction direction, int steps)
{
	return t_direction((direction - steps) & 7);
}

#endif
