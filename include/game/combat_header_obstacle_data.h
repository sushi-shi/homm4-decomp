// The name and the properties of an obstacle of the battlefields.
#ifndef COMBAT_HEADER_OBSTACLE_DATA_H
#define COMBAT_HEADER_OBSTACLE_DATA_H

#include <string>

#include "combat_object_model.h"

struct t_combat_header_obstacle_data
{
	std::string                name;
	t_combat_object_model_base model;
};

#endif
