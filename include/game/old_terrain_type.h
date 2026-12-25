// The terrains of the first maps, which had none for the caves.
//
// Evidence: the debug map names the function and the type; the names of the values are lost.
#ifndef OLD_TERRAIN_TYPE_H
#define OLD_TERRAIN_TYPE_H

#include <assert.h>

#include "terrain_type.h"
#include "va.h"

enum t_old_terrain_type
{
	k_old_terrain_count = 19
};

inline t_terrain_type translate(t_old_terrain_type old_type)
{
	DATA(0x00970a24)
	static t_terrain_type const k_terrain_type_table[k_old_terrain_count] = {
		k_terrain_water,
		k_terrain_grass,
		k_terrain_rough,
		k_terrain_swamp,
		k_terrain_volcanic,
		k_terrain_snow,
		k_terrain_sand,
		k_terrain_dirt,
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
		k_terrain_special_combat,
	};

	assert(old_type >= 0 && old_type < k_old_terrain_count);
	return k_terrain_type_table[old_type];
}

#endif
