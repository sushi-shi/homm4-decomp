// How dangerous the cells of the adventure map are for an army, by get_map_index().
#ifndef DANGER_MAP_H
#define DANGER_MAP_H

#include <vector>

#include "counted_object.h"
#include "isometric_map.h"

class t_danger_map : public std::vector<float>, public t_counted_object
{
}; // SIZE(t_danger_map, 0x18)

#endif
