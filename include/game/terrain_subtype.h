// The two looks of the first nine terrains. The numbers count for each terrain, so each of these is
// a subtype beside its own terrain only. The other terrains have one look, the 0.
//
// Evidence: terrain.cpp gives the subtypes the texts "water_1", "water_2" and so on, which are
// "Water, Shallow" and "Water, Deep" on the screen. The names are ours, after these words; snow_1
// and dirt_1 are "Snow" and "Dirt" alone.
#ifndef TERRAIN_SUBTYPE_H
#define TERRAIN_SUBTYPE_H

enum t_terrain_subtype
{
	k_water_shallow = 0,
	k_water_deep = 1,
	k_grass_dry = 0,
	k_grass_lush = 1,
	k_rough_rocky = 0,
	k_rough_sun_baked = 1,
	k_swamp_deep = 0,
	k_swamp_shallow = 1,
	k_volcanic_hot = 0,
	k_volcanic_cool = 1,
	k_snow_plain = 0,
	k_snow_ice = 1,
	k_sand_beach = 0,
	k_sand_desert = 1,
	k_dirt_plain = 0,
	k_dirt_mossy = 1,
	k_subterranean_dirt = 0,
	k_subterranean_rock = 1
};

#endif
