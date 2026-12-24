// How dangerous the cells of the adventure map are for an army.
#ifndef DANGER_MAP_H
#define DANGER_MAP_H

#include <vector>

#include "counted_object.h"

class t_danger_map : public t_counted_object
{
public:
	std::vector<float> values; // by get_map_index()
};

#endif
