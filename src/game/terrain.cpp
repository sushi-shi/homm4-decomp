#include "precompiled.h"

#include "terrain.h"

#include <assert.h>
#include <string.h>

#include "external_string.h"
#include "platform/runtime.h"

// The words of the terrains in the tables of the game.
char const* const k_terrain_keyword[k_terrain_count] = {
	"water",
	"grass",
	"rough",
	"swamp",
	"volcanic",
	"snow",
	"sand",
	"dirt",
	"subterranean",
	"river",
	"lava",
	"ice",
	"special_all",
	"special_life",
	"special_order",
	"special_death",
	"special_chaos",
	"special_nature",
	"special_combat"
};

static t_external_string const k_water_1_name_str("water_1");
static t_external_string const k_water_2_name_str("water_2");
static t_external_string const k_grass_1_name_str("grass_1");
static t_external_string const k_grass_2_name_str("grass_2");
static t_external_string const k_rough_1_name_str("rough_1");
static t_external_string const k_rough_2_name_str("rough_2");
static t_external_string const k_swamp_1_name_str("swamp_1");
static t_external_string const k_swamp_2_name_str("swamp_2");
static t_external_string const k_lava_1_name_str("volcanic_1");
static t_external_string const k_lava_2_name_str("volcanic_2");
static t_external_string const k_snow_1_name_str("snow_1");
static t_external_string const k_snow_2_name_str("snow_2");
static t_external_string const k_sand_1_name_str("sand_1");
static t_external_string const k_sand_2_name_str("sand_2");
static t_external_string const k_dirt_1_name_str("dirt_1");
static t_external_string const k_dirt_2_name_str("dirt_2");
static t_external_string const k_subterranean_1_name_str("subterranean_1");
static t_external_string const k_subterranean_2_name_str("subterranean_2");
static t_external_string const k_water_river_name_str("water_river");
static t_external_string const k_lava_river_name_str("lava_river");
static t_external_string const k_ice_river_name_str("ice_river");
static t_external_string const k_magic_all_name_str("all.special");
static t_external_string const k_magic_life_name_str("life.special");
static t_external_string const k_magic_order_name_str("order.special");
static t_external_string const k_magic_death_name_str("death.special");
static t_external_string const k_magic_chaos_name_str("chaos.special");
static t_external_string const k_magic_nature_name_str("nature.special");
static t_external_string const k_might_name_str("combat.special");
static t_external_string const k_water_1_description_str("water_1.description");
static t_external_string const k_water_2_description_str("water_2.description");
static t_external_string const k_grass_1_description_str("grass_1.description");
static t_external_string const k_grass_2_description_str("grass_2.description");
static t_external_string const k_rough_1_description_str("rough_1.description");
static t_external_string const k_rough_2_description_str("rough_2.description");
static t_external_string const k_swamp_1_description_str("swamp_1.description");
static t_external_string const k_swamp_2_description_str("swamp_2.description");
static t_external_string const k_lava_1_description_str("volcanic_1.description");
static t_external_string const k_lava_2_description_str("volcanic_2.description");
static t_external_string const k_snow_1_description_str("snow_1.description");
static t_external_string const k_snow_2_description_str("snow_2.description");
static t_external_string const k_sand_1_description_str("sand_1.description");
static t_external_string const k_sand_2_description_str("sand_2.description");
static t_external_string const k_dirt_1_description_str("dirt_1.description");
static t_external_string const k_dirt_2_description_str("dirt_2.description");
static t_external_string const k_subterranean_1_description_str("subterranean_1.description");
static t_external_string const k_subterranean_2_description_str("subterranean_2.description");
static t_external_string const k_water_river_description_str("water_river.description");
static t_external_string const k_lava_river_description_str("lava_river.description");
static t_external_string const k_ice_river_description_str("ice_river.description");
static t_external_string const k_magic_all_description_str("all.special.description");
static t_external_string const k_magic_life_description_str("life.special.description");
static t_external_string const k_magic_order_description_str("order.special.description");
static t_external_string const k_magic_death_description_str("death.special.description");
static t_external_string const k_magic_chaos_description_str("chaos.special.description");
static t_external_string const k_magic_nature_description_str("nature.special.description");
static t_external_string const k_might_description_str("combat.special.description");
static t_external_string const k_road_none_name_str("road.none.terrain");
static t_external_string const k_road_1_name_str("Road_1");
static t_external_string const k_road_2_name_str("Road_2");
static t_external_string const k_road_3_name_str("Road_3");
static t_external_string const k_road_none_description_str("road.none.terrain.description");
static t_external_string const k_road_1_description_str("Road_1.description");
static t_external_string const k_road_2_description_str("Road_2.description");
static t_external_string const k_road_3_description_str("Road_3.description");
static t_external_string const k_rock_terrain_none_name_str("rock.none.terrain");
static t_external_string const k_rock_terrain_cave_name_str("rock.cave.terrain");
static t_external_string const k_rock_terrain_stone_name_str("rock.Stone.terrain");
static t_external_string const k_rock_terrain_none_description_str("rock.none.terrain.description");
static t_external_string const k_rock_terrain_cave_description_str("rock.cave.terrain.description");
static t_external_string const k_rock_terrain_stone_description_str("rock.Stone.terrain.description");

t_terrain_type get_terrain_type(std::string const& keyword)
{
	for (i32 terrain = 0; terrain < k_terrain_count; terrain++)
	{
		if (platform::stricmp(keyword.c_str(), k_terrain_keyword[terrain]) == 0)
			return static_cast<t_terrain_type>(terrain);
	}
	return k_terrain_count;
}

namespace
{
	struct t_terrain_type_properties_base
	{
		t_terrain_type_properties_base(t_external_string const& new_name, t_external_string const& new_description)
			: name(new_name), description(new_description)
		{
		}

		t_external_string const& name;
		t_external_string const& description;
	};

	struct t_terrain_type_properties
	{
		t_terrain_type_properties(t_terrain_type new_basic_terrain, t_terrain_type_properties_base const* new_subtypes)
			: basic_terrain(new_basic_terrain), subtypes(new_subtypes)
		{
		}

		t_terrain_type                        basic_terrain;
		t_terrain_type_properties_base const* subtypes;
	};

	typedef t_terrain_type_properties const t_terrain_type_properties_array[k_terrain_count];

	// For every terrain the names and descriptions of its subtypes and the basic terrain it counts
	// as, which decides its music and its battlefield among other things. The nine grounds have two
	// subtypes and are their own basic terrain. Rivers and special grounds have one subtype and
	// stand for a ground: the water river for water, the ice river for snow, the lava river and the
	// grounds of death and chaos magic for volcanic, all other special grounds for grass.
	t_terrain_type_properties_array& get_terrain_type_properties_array()
	{
		static t_terrain_type_properties_base const k_water_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_water_1_name_str, k_water_1_description_str),
			t_terrain_type_properties_base(k_water_2_name_str, k_water_2_description_str)
		};
		static t_terrain_type_properties_base const k_grass_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_grass_1_name_str, k_grass_1_description_str),
			t_terrain_type_properties_base(k_grass_2_name_str, k_grass_2_description_str)
		};
		static t_terrain_type_properties_base const k_rough_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_rough_1_name_str, k_rough_1_description_str),
			t_terrain_type_properties_base(k_rough_2_name_str, k_rough_2_description_str)
		};
		static t_terrain_type_properties_base const k_swamp_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_swamp_1_name_str, k_swamp_1_description_str),
			t_terrain_type_properties_base(k_swamp_2_name_str, k_swamp_2_description_str)
		};
		static t_terrain_type_properties_base const k_lava_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_lava_1_name_str, k_lava_1_description_str),
			t_terrain_type_properties_base(k_lava_2_name_str, k_lava_2_description_str)
		};
		static t_terrain_type_properties_base const k_snow_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_snow_1_name_str, k_snow_1_description_str),
			t_terrain_type_properties_base(k_snow_2_name_str, k_snow_2_description_str)
		};
		static t_terrain_type_properties_base const k_sand_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_sand_1_name_str, k_sand_1_description_str),
			t_terrain_type_properties_base(k_sand_2_name_str, k_sand_2_description_str)
		};
		static t_terrain_type_properties_base const k_dirt_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_dirt_1_name_str, k_dirt_1_description_str),
			t_terrain_type_properties_base(k_dirt_2_name_str, k_dirt_2_description_str)
		};
		static t_terrain_type_properties_base const k_subterranean_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_subterranean_1_name_str, k_subterranean_1_description_str),
			t_terrain_type_properties_base(k_subterranean_2_name_str, k_subterranean_2_description_str)
		};
		static t_terrain_type_properties_base const k_water_river_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_water_river_name_str, k_water_river_description_str)
		};
		static t_terrain_type_properties_base const k_lava_river_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_lava_river_name_str, k_lava_river_description_str)
		};
		static t_terrain_type_properties_base const k_ice_river_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_ice_river_name_str, k_ice_river_description_str)
		};
		static t_terrain_type_properties_base const k_magic_all_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_all_name_str, k_magic_all_description_str)
		};
		static t_terrain_type_properties_base const k_magic_life_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_life_name_str, k_magic_life_description_str)
		};
		static t_terrain_type_properties_base const k_magic_order_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_order_name_str, k_magic_order_description_str)
		};
		static t_terrain_type_properties_base const k_magic_death_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_death_name_str, k_magic_death_description_str)
		};
		static t_terrain_type_properties_base const k_magic_chaos_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_chaos_name_str, k_magic_chaos_description_str)
		};
		static t_terrain_type_properties_base const k_magic_nature_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_nature_name_str, k_magic_nature_description_str)
		};
		static t_terrain_type_properties_base const k_might_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_might_name_str, k_might_description_str)
		};
		static t_terrain_type_properties const k_terrain_type_properties_array[k_terrain_count] = {
			t_terrain_type_properties(k_terrain_water, k_water_subtype_properties_array),
			t_terrain_type_properties(k_terrain_grass, k_grass_subtype_properties_array),
			t_terrain_type_properties(k_terrain_rough, k_rough_subtype_properties_array),
			t_terrain_type_properties(k_terrain_swamp, k_swamp_subtype_properties_array),
			t_terrain_type_properties(k_terrain_volcanic, k_lava_subtype_properties_array),
			t_terrain_type_properties(k_terrain_snow, k_snow_subtype_properties_array),
			t_terrain_type_properties(k_terrain_sand, k_sand_subtype_properties_array),
			t_terrain_type_properties(k_terrain_dirt, k_dirt_subtype_properties_array),
			t_terrain_type_properties(k_terrain_subterranean, k_subterranean_subtype_properties_array),
			t_terrain_type_properties(k_terrain_water, k_water_river_subtype_properties_array),
			t_terrain_type_properties(k_terrain_volcanic, k_lava_river_subtype_properties_array),
			t_terrain_type_properties(k_terrain_snow, k_ice_river_subtype_properties_array),
			t_terrain_type_properties(k_terrain_grass, k_magic_all_subtype_properties_array),
			t_terrain_type_properties(k_terrain_grass, k_magic_life_subtype_properties_array),
			t_terrain_type_properties(k_terrain_grass, k_magic_order_subtype_properties_array),
			t_terrain_type_properties(k_terrain_volcanic, k_magic_death_subtype_properties_array),
			t_terrain_type_properties(k_terrain_volcanic, k_magic_chaos_subtype_properties_array),
			t_terrain_type_properties(k_terrain_grass, k_magic_nature_subtype_properties_array),
			t_terrain_type_properties(k_terrain_grass, k_might_subtype_properties_array)
		};

		return k_terrain_type_properties_array;
	}

	inline t_terrain_type_properties const& get_terrain_type_properties(t_terrain_type terrain)
	{
		assert(terrain >= 0 && terrain < k_terrain_count);

		static t_terrain_type_properties_array& k_properties_array = get_terrain_type_properties_array();

		return k_properties_array[terrain];
	}
}

t_terrain_type get_basic_terrain(t_terrain_type terrain)
{
	return get_terrain_type_properties(terrain).basic_terrain;
}

std::string const& get_terrain_type_name(t_terrain_type terrain, i32 subtype)
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	assert(subtype >= 0 && subtype < get_terrain_subtype_count(terrain));
	return get_terrain_type_properties(terrain).subtypes[subtype].name;
}

std::string const& get_terrain_type_description(t_terrain_type terrain, i32 subtype)
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	assert(subtype >= 0 && subtype < get_terrain_subtype_count(terrain));
	return get_terrain_type_properties(terrain).subtypes[subtype].description;
}

namespace
{
	inline t_terrain_type_properties_base const& get_road_type_properties(t_road_type type)
	{
		assert(type >= 0 && type < k_road_type_count);

		static t_terrain_type_properties_base const k_properties_array[k_road_type_count] = {
			t_terrain_type_properties_base(k_road_none_name_str, k_road_none_description_str),
			t_terrain_type_properties_base(k_road_1_name_str, k_road_1_description_str),
			t_terrain_type_properties_base(k_road_2_name_str, k_road_2_description_str),
			t_terrain_type_properties_base(k_road_3_name_str, k_road_3_description_str)
		};

		return k_properties_array[type];
	}
}

std::string const& get_road_type_name(t_road_type type)
{
	return get_road_type_properties(type).name;
}

std::string const& get_road_type_description(t_road_type type)
{
	return get_road_type_properties(type).description;
}

namespace
{
	inline t_terrain_type_properties_base const& get_rock_terrain_type_properties(t_rock_terrain_type type)
	{
		assert(type >= 0 && type < k_rock_terrain_type_count);

		static t_terrain_type_properties_base const k_properties_array[k_rock_terrain_type_count] = {
			t_terrain_type_properties_base(k_rock_terrain_none_name_str, k_rock_terrain_none_description_str),
			t_terrain_type_properties_base(k_rock_terrain_cave_name_str, k_rock_terrain_cave_description_str),
			t_terrain_type_properties_base(k_rock_terrain_stone_name_str, k_rock_terrain_stone_description_str)
		};

		return k_properties_array[type];
	}
}

std::string const& get_rock_terrain_type_name(t_rock_terrain_type type)
{
	return get_rock_terrain_type_properties(type).name;
}

std::string const& get_rock_terrain_type_description(t_rock_terrain_type type)
{
	return get_rock_terrain_type_properties(type).description;
}
