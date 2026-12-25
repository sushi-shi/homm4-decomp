// The kinds of terrain, in the order in which maps number them.
//
// Evidence: the table of keywords at 0x009958d8. The names of the constants are
// ours, after the keywords.
#ifndef TERRAIN_TYPE_H
#define TERRAIN_TYPE_H

#include <assert.h>

enum t_terrain_type
{
	k_terrain_water,
	k_terrain_grass,
	k_terrain_rough,
	k_terrain_swamp,
	k_terrain_volcanic,
	k_terrain_snow,
	k_terrain_sand,
	k_terrain_dirt,
	k_terrain_subterranean,
	k_terrain_river,
	k_terrain_lava,
	k_terrain_ice,
	k_terrain_special_all,
	k_terrain_special_life,
	k_terrain_special_order,
	k_terrain_special_death,
	k_terrain_special_chaos,
	k_terrain_special_nature,
	k_terrain_special_combat,
	k_terrain_count
};

// Where an army needs a boat.
inline bool is_water_terrain(t_terrain_type terrain)
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	return terrain == k_terrain_water || terrain == k_terrain_river || terrain == k_terrain_lava
	       || terrain == k_terrain_ice;
}

#endif
