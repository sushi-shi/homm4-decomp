// A cell of the adventure map.
//
// Evidence: the debug map has the names of the classes and their constructors; the bool is only
// known from the constructors, and its meaning is open.
#ifndef ADV_MAP_POINT_H
#define ADV_MAP_POINT_H

#include "map_point_2d.h"

struct t_level_map_point_2d : public t_map_point_2d
{
	t_level_map_point_2d()
		: level(0)
	{
	}
	t_level_map_point_2d(int new_column, int new_row, int new_level)
		: t_map_point_2d(new_column, new_row), level(new_level)
	{
	}
	t_level_map_point_2d(t_map_point_2d const& point, int new_level)
		: t_map_point_2d(point), level(new_level)
	{
	}

	int level;
};

struct t_adv_map_point : public t_level_map_point_2d
{
	t_adv_map_point()
	{
	}
	t_adv_map_point(t_level_map_point_2d const& point, bool new_unknown_c)
		: t_level_map_point_2d(point), unknown_c(new_unknown_c)
	{
	}

	bool unknown_c;
};

#endif
