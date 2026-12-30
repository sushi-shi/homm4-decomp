// What an obstacle brush passes to the function that places its obstacles.
//
// Ours, not proven: a header of its own.
#ifndef PLACE_OBJECT_CALLBACK_PARAMS_H
#define PLACE_OBJECT_CALLBACK_PARAMS_H

#include <map>
#include <memory>

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "editor_adv_object.h"
#include "vector_set.h"

// An obstacle that a brush wants to place. Who places it fills in the rest.
struct t_place_object_callback_params
{
	std::unique_ptr<t_editor_adv_object> object;
	t_level_map_point_2d               pos;
	std::map<t_map_point_2d, i32>      height_map; // the new heights of the corners of the tiles

	// Set by the callback.
	i32                          object_id;
	t_vector_set<t_map_point_2d> points;         // whose ground has changed
	std::map<i32, i32>           height_changes; // of the objects that stand there
};

#endif
