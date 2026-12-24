// Cells of a map.
//
// Evidence: the debug map has a constructor, a copy constructor and an assignment of its own.
#ifndef MAP_POINT_2D_LIST_H
#define MAP_POINT_2D_LIST_H

#include <list>

#include "map_point_2d.h"

class t_map_point_2d_list : public std::list<t_map_point_2d>
{
public:
	t_map_point_2d_list()
	{
	}
};

#endif
