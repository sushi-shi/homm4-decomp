// The kinds of terrain, in the order in which maps number them. Where the game shows
// another name, it stands behind the constant.
//
// Evidence: the table of keywords at 0x009958d8. The names of the constants are
// ours, after the keywords.
#ifndef TERRAIN_TYPE_H
#define TERRAIN_TYPE_H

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
	k_terrain_special_all,    // Magic Plains
	k_terrain_special_life,   // Field of Life
	k_terrain_special_order,  // Enchanted Stone
	k_terrain_special_death,  // Cursed Ground
	k_terrain_special_chaos,  // Scorched Earth
	k_terrain_special_nature, // Magic Garden
	k_terrain_special_combat, // Field of Glory
	k_terrain_count
};

int const k_basic_terrain_count = k_terrain_subterranean + 1; // get_basic_terrain() gives one of these

#endif
