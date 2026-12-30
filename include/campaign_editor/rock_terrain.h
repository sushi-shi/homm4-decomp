// The walls at the edge of painted rock.
#ifndef ROCK_TERRAIN_H
#define ROCK_TERRAIN_H

#include "fixed_ints.h"

class t_editor_adventure_map;
struct t_level_map_point_2d;

// Returns true if the tile's transition flag changed. A wall can be exchanged
// without changing that flag. Each ID is -1 when there was no such change of object.
bool update_rock_terrain(t_editor_adventure_map& map, t_level_map_point_2d const& point, i32& added_id, i32& removed_id);

#endif
