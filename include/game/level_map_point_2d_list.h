// Cells of one level each, in a list: the exits of a teleporter, the places where an army can go
// aboard.
#ifndef LEVEL_MAP_POINT_2D_LIST_H
#define LEVEL_MAP_POINT_2D_LIST_H

#include <list>

#include "adv_map_point.h"

class t_level_map_point_2d_list : public std::list<t_level_map_point_2d>
{
};

#endif
