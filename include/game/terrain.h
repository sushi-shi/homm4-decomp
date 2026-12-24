// The kinds of terrain, roads and rocks.
#ifndef TERRAIN_H
#define TERRAIN_H

#include <assert.h>
#include <string>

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
enum t_rock_terrain_type
{
	k_rock_none,
	k_rock_cave,
	k_rock_stone,
	k_rock_terrain_type_count
};

extern char const* const k_terrain_keyword[k_terrain_type_count];

// The special terrains look like one of the others.
t_terrain_type get_basic_terrain(t_terrain_type terrain);
// k_terrain_type_count for an unknown word
t_terrain_type     get_terrain_type(std::string const& keyword);
std::string const& get_terrain_type_description(t_terrain_type terrain, int subtype);
std::string const& get_terrain_type_name(t_terrain_type terrain, int subtype);
std::string const& get_road_type_description(t_road_type type);
std::string const& get_road_type_name(t_road_type type);
std::string const& get_rock_terrain_type_description(t_rock_terrain_type type);
std::string const& get_rock_terrain_type_name(t_rock_terrain_type type);

// Most terrains exist in a poor and a rich variant.
inline int get_terrain_subtype_count(t_terrain_type terrain)
{
	DATA(0x009709d8)
	static int const k_subtype_count_array[k_terrain_type_count] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

	assert(terrain >= 0 && terrain < k_terrain_type_count);
	return k_subtype_count_array[terrain];
}

#endif
