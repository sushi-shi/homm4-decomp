#include "precompiled.h"

#include "angle.h"

#include "map_point_2d.h"
#include "screen_point.h"
#include "va.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>

DATA(0x0097a9b0)
double const k_pi = 3.14159265358979323846;

VA(0x0051ed60, 0x3a)
int get_angle(t_map_point_2d const& vector)
{
	int angle = atan2(double(vector.column), double(-vector.row)) * -180.0 / k_pi;

	return (360 - angle) % 360;
}

// How far two directions are apart, 0 to 180.
VA(0x0051eda0, 0x27)
int get_difference(int angle_1, int angle_2)
{
	int result = abs(angle_1 - angle_2) % 360;

	if (result > 180)
		result = 360 - result;
	return result;
}

VA(0x0051edd0, 0x21)
t_direction get_direction(int angle)
{
	assert(angle >= 0);
	return t_direction((angle * 2 + 45) / 90 & 7);
}

VA(0x0051ee00, 0x6f)
t_direction get_direction(t_map_point_2d const& start, t_map_point_2d const& end)
{
	return get_direction(get_angle(start, end));
}

VA(0x0051ee70, 0x55)
int get_angle(t_map_point_2d const& start, t_map_point_2d const& end)
{
	return get_angle(end - start);
}

// The angle on the map between two points of the screen, where a cell is twice as wide as it is high.
VA(0x0051eed0, 0x5a)
int get_map_angle(t_screen_point const& start, t_screen_point const& end)
{
	t_screen_point distance = end - start;
	int            angle = atan2(double(distance.y / 2), double(distance.x)) * -180.0 / k_pi;

	return (405 - angle) % 360;
}
