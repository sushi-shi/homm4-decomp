// What an obstacle brush passes to the function that places its obstacles.
//
// Evidence: the name of the class is in the type information. map_window reads the brushes, and its
// maps of heights are completed behind all classes of its headers, so the class stands in none that
// it reads.
#ifndef PLACE_OBJECT_CALLBACK_PARAMS_H
#define PLACE_OBJECT_CALLBACK_PARAMS_H

#include <map>
#include <memory>

#include "adv_map_point.h"
#include "editor_adv_object.h"
#include "vector_set.h"

// An obstacle that a brush wants to place. Who places it fills in the rest.
struct t_place_object_callback_params
{
	std::auto_ptr<t_editor_adv_object> object;
	t_level_map_point_2d               pos;
	std::map<t_map_point_2d, int>      height_map; // the new heights of the corners of the tiles

	// Set by the callback.
	int                          object_id;
	t_vector_set<t_map_point_2d> points;         // whose ground has changed
	std::map<int, int>           height_changes; // of the objects that stand there
}; // SIZE(t_place_object_callback_params, 0x48)

#endif
