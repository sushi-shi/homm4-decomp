// The name and the properties of an obstacle of the battlefields.
//
// Evidence: in the debug build summon_obstacle and the front of combat_obstacle_placer know this
// type and have not read combat_header_table.h: its two constants do not count there. So it has a
// header of its own. The names of the members are ours.
#ifndef COMBAT_HEADER_OBSTACLE_DATA_H
#define COMBAT_HEADER_OBSTACLE_DATA_H

#include <string>

#include "combat_object_model.h"

struct t_combat_header_obstacle_data
{
	std::string                name;
	t_combat_object_model_base model;
}; // SIZE(t_combat_header_obstacle_data, 0x38)

#endif
