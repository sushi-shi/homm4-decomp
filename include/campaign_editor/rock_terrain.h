// The walls at the edge of painted rock.
#ifndef ROCK_TERRAIN_H
#define ROCK_TERRAIN_H

class t_editor_adventure_map;
struct t_level_map_point_2d;

// Each number is -1 when no object was added or removed.
bool update_rock_terrain(t_editor_adventure_map& map, t_level_map_point_2d const& point, int& added, int& removed);

#endif
