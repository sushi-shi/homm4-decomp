// Angles in degrees, and the eight directions of the isometric map. 0 is the northeast, where the
// row becomes smaller, 90 the southeast, where the column grows.
//
// On the screen:
//
//                  north 315
//      northwest 270       northeast 0
//     west 225                  east 45
//      southwest 180       southeast 90
//                  south 135
#ifndef ANGLE_H
#define ANGLE_H

#include "fixed_ints.h"
#include "direction.h"

struct t_map_point_2d;
struct t_screen_point;

i32         get_angle(t_map_point_2d const& vector);
i32         get_angle(t_map_point_2d const& start, t_map_point_2d const& end);
inline i32  get_angle(t_direction direction)
{
	return direction * 45;
}
i32         get_difference(i32 angle_1, i32 angle_2);
i32         get_map_angle(t_screen_point const& start, t_screen_point const& end);
t_direction get_direction(i32 angle);
t_direction get_direction(t_map_point_2d const& start, t_map_point_2d const& end);

#endif
