// A place on the battlefield with its height above the ground.
#ifndef MAP_POINT_3D_H
#define MAP_POINT_3D_H

#include "map_point_2d.h"

struct t_map_point_3d : public t_map_point_2d
{
	t_map_point_3d()
		: height(0)
	{
	}
	t_map_point_3d(int new_column, int new_row, int new_height)
		: t_map_point_2d(new_column, new_row), height(new_height)
	{
	}
	t_map_point_3d(t_map_point_2d const& point, int new_height)
		: t_map_point_2d(point), height(new_height)
	{
	}

	int height;
};

#endif
