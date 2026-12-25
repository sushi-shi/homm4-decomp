#include "precompiled.h"

#include "obstacle_brush_layer_map.h"

#include <algorithm>

#include "adv_map_point.h"

// Dead in retail (never called): only the editor calls it.
t_vector_set<t_map_point_2d> get_differing_points(t_isometric_map<int> const& left, t_isometric_map<int> const& right)
{
	t_vector_set<t_map_point_2d> result;
	t_level_map_point_2d         point;
	int                          levels = std::_cpp_min(left.get_levels(), right.get_levels());

	for (point.level = 0; point.level < levels; point.level++)
	{
		for (point.row = 0; point.row < left.get_size(); point.row++)
		{
			int end = left.get_row_end(point.row);

			for (point.column = left.get_row_start(point.row); point.column < end; point.column++)
			{
				if (left.get(point) != right.get(point))
					result.insert(point);
			}
		}
	}
	return result;
}
