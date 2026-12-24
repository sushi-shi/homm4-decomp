// The kinds of terrain, roads and rocks.
#ifndef TERRAIN_H
#define TERRAIN_H

#include <assert.h>

#include "terrain_type.h"
#include "va.h"

enum t_road_type
{
	k_road_none,
	k_road_gravel,
	k_road_dirt,
	k_road_cobblestone,
	k_road_type_count
};

// Returns the terrain that a kind of terrain is a variant of.
t_terrain_type get_basic_terrain(t_terrain_type type);

// Most terrains exist in a poor and a rich variant.
inline int get_terrain_subtype_count(t_terrain_type terrain)
{
	DATA(0x009709d8)
	static int const k_subtype_count_array[k_terrain_type_count] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

	assert(terrain >= 0 && terrain < k_terrain_type_count);
	return k_subtype_count_array[terrain];
}

#endif
