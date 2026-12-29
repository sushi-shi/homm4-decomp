// What an obstacle brush passes to the function that places its obstacles.
//
// Chosen for the match, not proven: a header of its own. The struct has members of
// std::map<t_map_point_2d, int>, and map_window has the functions of that map behind those of the
// map that is keyed by its own t_map_key, so no header that it reads defines the struct. It reads
// all headers that the two users of the struct have in common, that of the layer too: it calls a
// member of t_obstacle_paint_brush, which holds the layers by value, and std::list of VC6 does not
// take an undefined class. The name of the struct is in the type information.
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
