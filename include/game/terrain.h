// The kinds of terrain.
#ifndef TERRAIN_H
#define TERRAIN_H

enum t_terrain_type;

// Returns the terrain that a kind of terrain is a variant of.
t_terrain_type get_basic_terrain(t_terrain_type type);

#endif
