#include "precompiled.h"

#include "terrain.h"

#include <assert.h>
#include <string.h>

#include "external_string.h"

// The words of the terrains in the tables of the game.
DATA_AT(0x009958d8)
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

DATA_AT(0x00acf810)
static t_external_string const k_water_1_name_str("water_1");
DATA_AT(0x00acf7f8)
static t_external_string const k_water_2_name_str("water_2");
DATA_AT(0x00acf7e0)
static t_external_string const k_grass_1_name_str("grass_1");
DATA_AT(0x00acf7c8)
static t_external_string const k_grass_2_name_str("grass_2");
DATA_AT(0x00acf7b0)
static t_external_string const k_rough_1_name_str("rough_1");
DATA_AT(0x00acf798)
static t_external_string const k_rough_2_name_str("rough_2");
DATA_AT(0x00acf780)
static t_external_string const k_swamp_1_name_str("swamp_1");
DATA_AT(0x00acf768)
static t_external_string const k_swamp_2_name_str("swamp_2");
DATA_AT(0x00acf750)
static t_external_string const k_lava_1_name_str("volcanic_1");
DATA_AT(0x00acf738)
static t_external_string const k_lava_2_name_str("volcanic_2");
DATA_AT(0x00acf720)
static t_external_string const k_snow_1_name_str("snow_1");
DATA_AT(0x00acf708)
static t_external_string const k_snow_2_name_str("snow_2");
DATA_AT(0x00acf6f0)
static t_external_string const k_sand_1_name_str("sand_1");
DATA_AT(0x00acf6d8)
static t_external_string const k_sand_2_name_str("sand_2");
DATA_AT(0x00acf6c0)
static t_external_string const k_dirt_1_name_str("dirt_1");
DATA_AT(0x00acf6a8)
static t_external_string const k_dirt_2_name_str("dirt_2");
DATA_AT(0x00acf690)
static t_external_string const k_subterranean_1_name_str("subterranean_1");
DATA_AT(0x00acf678)
static t_external_string const k_subterranean_2_name_str("subterranean_2");
DATA_AT(0x00acf660)
static t_external_string const k_water_river_name_str("water_river");
DATA_AT(0x00acf648)
static t_external_string const k_lava_river_name_str("lava_river");
DATA_AT(0x00acf630)
static t_external_string const k_ice_river_name_str("ice_river");
DATA_AT(0x00acf618)
static t_external_string const k_magic_all_name_str("all.special");
DATA_AT(0x00acf600)
static t_external_string const k_magic_life_name_str("life.special");
DATA_AT(0x00acf5e8)
static t_external_string const k_magic_order_name_str("order.special");
DATA_AT(0x00acf5d0)
static t_external_string const k_magic_death_name_str("death.special");
DATA_AT(0x00acf5b8)
static t_external_string const k_magic_chaos_name_str("chaos.special");
DATA_AT(0x00acf5a0)
static t_external_string const k_magic_nature_name_str("nature.special");
DATA_AT(0x00acf588)
static t_external_string const k_might_name_str("combat.special");
DATA_AT(0x00acf570)
static t_external_string const k_water_1_description_str("water_1.description");
DATA_AT(0x00acf558)
static t_external_string const k_water_2_description_str("water_2.description");
DATA_AT(0x00acf540)
static t_external_string const k_grass_1_description_str("grass_1.description");
DATA_AT(0x00acf528)
static t_external_string const k_grass_2_description_str("grass_2.description");
DATA_AT(0x00acf510)
static t_external_string const k_rough_1_description_str("rough_1.description");
DATA_AT(0x00acf4f8)
static t_external_string const k_rough_2_description_str("rough_2.description");
DATA_AT(0x00acf4e0)
static t_external_string const k_swamp_1_description_str("swamp_1.description");
DATA_AT(0x00acf4c8)
static t_external_string const k_swamp_2_description_str("swamp_2.description");
DATA_AT(0x00acf4b0)
static t_external_string const k_lava_1_description_str("volcanic_1.description");
DATA_AT(0x00acf498)
static t_external_string const k_lava_2_description_str("volcanic_2.description");
DATA_AT(0x00acf480)
static t_external_string const k_snow_1_description_str("snow_1.description");
DATA_AT(0x00acf468)
static t_external_string const k_snow_2_description_str("snow_2.description");
DATA_AT(0x00acf450)
static t_external_string const k_sand_1_description_str("sand_1.description");
DATA_AT(0x00acf438)
static t_external_string const k_sand_2_description_str("sand_2.description");
DATA_AT(0x00acf420)
static t_external_string const k_dirt_1_description_str("dirt_1.description");
DATA_AT(0x00acf408)
static t_external_string const k_dirt_2_description_str("dirt_2.description");
DATA_AT(0x00acf3f0)
static t_external_string const k_subterranean_1_description_str("subterranean_1.description");
DATA_AT(0x00acf3d8)
static t_external_string const k_subterranean_2_description_str("subterranean_2.description");
DATA_AT(0x00acf3c0)
static t_external_string const k_water_river_description_str("water_river.description");
DATA_AT(0x00acf3a8)
static t_external_string const k_lava_river_description_str("lava_river.description");
DATA_AT(0x00acf390)
static t_external_string const k_ice_river_description_str("ice_river.description");
DATA_AT(0x00acf378)
static t_external_string const k_magic_all_description_str("all.special.description");
DATA_AT(0x00acf360)
static t_external_string const k_magic_life_description_str("life.special.description");
DATA_AT(0x00acf348)
static t_external_string const k_magic_order_description_str("order.special.description");
DATA_AT(0x00acf330)
static t_external_string const k_magic_death_description_str("death.special.description");
DATA_AT(0x00acf318)
static t_external_string const k_magic_chaos_description_str("chaos.special.description");
DATA_AT(0x00acf300)
static t_external_string const k_magic_nature_description_str("nature.special.description");
DATA_AT(0x00acf2e8)
static t_external_string const k_might_description_str("combat.special.description");
DATA_AT(0x00acf2d0)
static t_external_string const k_road_none_name_str("road.none.terrain");
DATA_AT(0x00acf2b8)
static t_external_string const k_road_1_name_str("Road_1");
DATA_AT(0x00acf2a0)
static t_external_string const k_road_2_name_str("Road_2");
DATA_AT(0x00acf288)
static t_external_string const k_road_3_name_str("Road_3");
DATA_AT(0x00acf270)
static t_external_string const k_road_none_description_str("road.none.terrain.description");
DATA_AT(0x00acf258)
static t_external_string const k_road_1_description_str("Road_1.description");
DATA_AT(0x00acf240)
static t_external_string const k_road_2_description_str("Road_2.description");
DATA_AT(0x00acf228)
static t_external_string const k_road_3_description_str("Road_3.description");
DATA_AT(0x00acf210)
static t_external_string const k_rock_terrain_none_name_str("rock.none.terrain");
DATA_AT(0x00acf1f8)
static t_external_string const k_rock_terrain_cave_name_str("rock.cave.terrain");
DATA_AT(0x00acf1e0)
static t_external_string const k_rock_terrain_stone_name_str("rock.Stone.terrain");
DATA_AT(0x00acf1c8)
static t_external_string const k_rock_terrain_none_description_str("rock.none.terrain.description");
DATA_AT(0x00acf1b0)
static t_external_string const k_rock_terrain_cave_description_str("rock.cave.terrain.description");
DATA_AT(0x00acf198)
static t_external_string const k_rock_terrain_stone_description_str("rock.Stone.terrain.description");

VA(0x00884080, 0x45)
t_terrain_type get_terrain_type(std::string const& keyword)
{
	for (int terrain = 0; terrain < k_terrain_count; terrain++)
	{
		if (stricmp(keyword.c_str(), k_terrain_keyword[terrain]) == 0)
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
	VA(0x008840d0, 0x620)
	t_terrain_type_properties_array& get_terrain_type_properties_array()
	{
		DATA_AT(0x00acf180)
		static t_terrain_type_properties_base const k_water_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_water_1_name_str, k_water_1_description_str),
			t_terrain_type_properties_base(k_water_2_name_str, k_water_2_description_str)
		};
		DATA_AT(0x00acf170)
		static t_terrain_type_properties_base const k_grass_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_grass_1_name_str, k_grass_1_description_str),
			t_terrain_type_properties_base(k_grass_2_name_str, k_grass_2_description_str)
		};
		DATA_AT(0x00acf160)
		static t_terrain_type_properties_base const k_rough_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_rough_1_name_str, k_rough_1_description_str),
			t_terrain_type_properties_base(k_rough_2_name_str, k_rough_2_description_str)
		};
		DATA_AT(0x00acf150)
		static t_terrain_type_properties_base const k_swamp_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_swamp_1_name_str, k_swamp_1_description_str),
			t_terrain_type_properties_base(k_swamp_2_name_str, k_swamp_2_description_str)
		};
		DATA_AT(0x00acf140)
		static t_terrain_type_properties_base const k_lava_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_lava_1_name_str, k_lava_1_description_str),
			t_terrain_type_properties_base(k_lava_2_name_str, k_lava_2_description_str)
		};
		DATA_AT(0x00acf130)
		static t_terrain_type_properties_base const k_snow_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_snow_1_name_str, k_snow_1_description_str),
			t_terrain_type_properties_base(k_snow_2_name_str, k_snow_2_description_str)
		};
		DATA_AT(0x00acf120)
		static t_terrain_type_properties_base const k_sand_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_sand_1_name_str, k_sand_1_description_str),
			t_terrain_type_properties_base(k_sand_2_name_str, k_sand_2_description_str)
		};
		DATA_AT(0x00acf110)
		static t_terrain_type_properties_base const k_dirt_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_dirt_1_name_str, k_dirt_1_description_str),
			t_terrain_type_properties_base(k_dirt_2_name_str, k_dirt_2_description_str)
		};
		DATA_AT(0x00acf0f8)
		static t_terrain_type_properties_base const k_subterranean_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_subterranean_1_name_str, k_subterranean_1_description_str),
			t_terrain_type_properties_base(k_subterranean_2_name_str, k_subterranean_2_description_str)
		};
		DATA_AT(0x00acf0f0)
		static t_terrain_type_properties_base const k_water_river_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_water_river_name_str, k_water_river_description_str)
		};
		DATA_AT(0x00acf0e8)
		static t_terrain_type_properties_base const k_lava_river_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_lava_river_name_str, k_lava_river_description_str)
		};
		DATA_AT(0x00acf0e0)
		static t_terrain_type_properties_base const k_ice_river_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_ice_river_name_str, k_ice_river_description_str)
		};
		DATA_AT(0x00acf0d8)
		static t_terrain_type_properties_base const k_magic_all_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_all_name_str, k_magic_all_description_str)
		};
		DATA_AT(0x00acf0d0)
		static t_terrain_type_properties_base const k_magic_life_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_life_name_str, k_magic_life_description_str)
		};
		DATA_AT(0x00acf0c8)
		static t_terrain_type_properties_base const k_magic_order_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_order_name_str, k_magic_order_description_str)
		};
		DATA_AT(0x00acf0c0)
		static t_terrain_type_properties_base const k_magic_death_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_death_name_str, k_magic_death_description_str)
		};
		DATA_AT(0x00acf0b0)
		static t_terrain_type_properties_base const k_magic_chaos_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_chaos_name_str, k_magic_chaos_description_str)
		};
		DATA_AT(0x00acf0a8)
		static t_terrain_type_properties_base const k_magic_nature_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_magic_nature_name_str, k_magic_nature_description_str)
		};
		DATA_AT(0x00acf0a0)
		static t_terrain_type_properties_base const k_might_subtype_properties_array[] = {
			t_terrain_type_properties_base(k_might_name_str, k_might_description_str)
		};
		DATA_AT(0x00acf008)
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

		DATA_AT(0x00ad3a88)
		static t_terrain_type_properties_array& k_properties_array = get_terrain_type_properties_array();

		return k_properties_array[terrain];
	}
}

VA(0x00884830, 0x33)
t_terrain_type get_basic_terrain(t_terrain_type terrain)
{
	return get_terrain_type_properties(terrain).basic_terrain;
}

VA(0x00884870, 0x46)
std::string const& get_terrain_type_name(t_terrain_type terrain, int subtype)
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	assert(subtype >= 0 && subtype < get_terrain_subtype_count(terrain));
	return get_terrain_type_properties(terrain).subtypes[subtype].name;
}

VA(0x008848c0, 0x47)
std::string const& get_terrain_type_description(t_terrain_type terrain, int subtype)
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

		DATA_AT(0x00acf828)
		static t_terrain_type_properties_base const k_properties_array[k_road_type_count] = {
			t_terrain_type_properties_base(k_road_none_name_str, k_road_none_description_str),
			t_terrain_type_properties_base(k_road_1_name_str, k_road_1_description_str),
			t_terrain_type_properties_base(k_road_2_name_str, k_road_2_description_str),
			t_terrain_type_properties_base(k_road_3_name_str, k_road_3_description_str)
		};

		return k_properties_array[type];
	}
}

VA(0x00884910, 0x91)
std::string const& get_road_type_name(t_road_type type)
{
	return get_road_type_properties(type).name;
}

VA(0x008849b0, 0x91)
std::string const& get_road_type_description(t_road_type type)
{
	return get_road_type_properties(type).description;
}

namespace
{
	inline t_terrain_type_properties_base const& get_rock_terrain_type_properties(t_rock_terrain_type type)
	{
		assert(type >= 0 && type < k_rock_terrain_type_count);

		DATA_AT(0x00acf848)
		static t_terrain_type_properties_base const k_properties_array[k_rock_terrain_type_count] = {
			t_terrain_type_properties_base(k_rock_terrain_none_name_str, k_rock_terrain_none_description_str),
			t_terrain_type_properties_base(k_rock_terrain_cave_name_str, k_rock_terrain_cave_description_str),
			t_terrain_type_properties_base(k_rock_terrain_stone_name_str, k_rock_terrain_stone_description_str)
		};

		return k_properties_array[type];
	}
}

VA(0x00884a50, 0x7d)
std::string const& get_rock_terrain_type_name(t_rock_terrain_type type)
{
	return get_rock_terrain_type_properties(type).name;
}

VA(0x00884ad0, 0x7d)
std::string const& get_rock_terrain_type_description(t_rock_terrain_type type)
{
	return get_rock_terrain_type_properties(type).description;
}
