#include "precompiled.h"

#include "terrain.h"

#include <assert.h>
#include <string.h>

#include "external_string.h"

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

static t_external_string const k_water_1_name("water_1");
static t_external_string const k_water_2_name("water_2");
static t_external_string const k_grass_1_name("grass_1");
static t_external_string const k_grass_2_name("grass_2");
static t_external_string const k_rough_1_name("rough_1");
static t_external_string const k_rough_2_name("rough_2");
static t_external_string const k_swamp_1_name("swamp_1");
static t_external_string const k_swamp_2_name("swamp_2");
static t_external_string const k_volcanic_1_name("volcanic_1");
static t_external_string const k_volcanic_2_name("volcanic_2");
static t_external_string const k_snow_1_name("snow_1");
static t_external_string const k_snow_2_name("snow_2");
static t_external_string const k_sand_1_name("sand_1");
static t_external_string const k_sand_2_name("sand_2");
static t_external_string const k_dirt_1_name("dirt_1");
static t_external_string const k_dirt_2_name("dirt_2");
static t_external_string const k_subterranean_1_name("subterranean_1");
static t_external_string const k_subterranean_2_name("subterranean_2");
static t_external_string const k_water_river_name("water_river");
static t_external_string const k_lava_river_name("lava_river");
static t_external_string const k_ice_river_name("ice_river");
static t_external_string const k_special_all_name("all.special");
static t_external_string const k_special_life_name("life.special");
static t_external_string const k_special_order_name("order.special");
static t_external_string const k_special_death_name("death.special");
static t_external_string const k_special_chaos_name("chaos.special");
static t_external_string const k_special_nature_name("nature.special");
static t_external_string const k_special_combat_name("combat.special");
static t_external_string const k_water_1_description("water_1.description");
static t_external_string const k_water_2_description("water_2.description");
static t_external_string const k_grass_1_description("grass_1.description");
static t_external_string const k_grass_2_description("grass_2.description");
static t_external_string const k_rough_1_description("rough_1.description");
static t_external_string const k_rough_2_description("rough_2.description");
static t_external_string const k_swamp_1_description("swamp_1.description");
static t_external_string const k_swamp_2_description("swamp_2.description");
static t_external_string const k_volcanic_1_description("volcanic_1.description");
static t_external_string const k_volcanic_2_description("volcanic_2.description");
static t_external_string const k_snow_1_description("snow_1.description");
static t_external_string const k_snow_2_description("snow_2.description");
static t_external_string const k_sand_1_description("sand_1.description");
static t_external_string const k_sand_2_description("sand_2.description");
static t_external_string const k_dirt_1_description("dirt_1.description");
static t_external_string const k_dirt_2_description("dirt_2.description");
static t_external_string const k_subterranean_1_description("subterranean_1.description");
static t_external_string const k_subterranean_2_description("subterranean_2.description");
static t_external_string const k_water_river_description("water_river.description");
static t_external_string const k_lava_river_description("lava_river.description");
static t_external_string const k_ice_river_description("ice_river.description");
static t_external_string const k_special_all_description("all.special.description");
static t_external_string const k_special_life_description("life.special.description");
static t_external_string const k_special_order_description("order.special.description");
static t_external_string const k_special_death_description("death.special.description");
static t_external_string const k_special_chaos_description("chaos.special.description");
static t_external_string const k_special_nature_description("nature.special.description");
static t_external_string const k_special_combat_description("combat.special.description");
static t_external_string const k_no_road_name("road.none.terrain");
static t_external_string const k_road_1_name("Road_1");
static t_external_string const k_road_2_name("Road_2");
static t_external_string const k_road_3_name("Road_3");
static t_external_string const k_no_road_description("road.none.terrain.description");
static t_external_string const k_road_1_description("Road_1.description");
static t_external_string const k_road_2_description("Road_2.description");
static t_external_string const k_road_3_description("Road_3.description");
static t_external_string const k_no_rock_name("rock.none.terrain");
static t_external_string const k_cave_rock_name("rock.cave.terrain");
static t_external_string const k_stone_rock_name("rock.Stone.terrain");
static t_external_string const k_no_rock_description("rock.none.terrain.description");
static t_external_string const k_cave_rock_description("rock.cave.terrain.description");
static t_external_string const k_stone_rock_description("rock.Stone.terrain.description");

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

	t_terrain_type_properties_array& get_terrain_type_properties_array()
	{
		static t_terrain_type_properties_base const k_water[] = {
			t_terrain_type_properties_base(k_water_1_name, k_water_1_description),
			t_terrain_type_properties_base(k_water_2_name, k_water_2_description)
		};
		static t_terrain_type_properties_base const k_grass[] = {
			t_terrain_type_properties_base(k_grass_1_name, k_grass_1_description),
			t_terrain_type_properties_base(k_grass_2_name, k_grass_2_description)
		};
		static t_terrain_type_properties_base const k_rough[] = {
			t_terrain_type_properties_base(k_rough_1_name, k_rough_1_description),
			t_terrain_type_properties_base(k_rough_2_name, k_rough_2_description)
		};
		static t_terrain_type_properties_base const k_swamp[] = {
			t_terrain_type_properties_base(k_swamp_1_name, k_swamp_1_description),
			t_terrain_type_properties_base(k_swamp_2_name, k_swamp_2_description)
		};
		static t_terrain_type_properties_base const k_volcanic[] = {
			t_terrain_type_properties_base(k_volcanic_1_name, k_volcanic_1_description),
			t_terrain_type_properties_base(k_volcanic_2_name, k_volcanic_2_description)
		};
		static t_terrain_type_properties_base const k_snow[] = {
			t_terrain_type_properties_base(k_snow_1_name, k_snow_1_description),
			t_terrain_type_properties_base(k_snow_2_name, k_snow_2_description)
		};
		static t_terrain_type_properties_base const k_sand[] = {
			t_terrain_type_properties_base(k_sand_1_name, k_sand_1_description),
			t_terrain_type_properties_base(k_sand_2_name, k_sand_2_description)
		};
		static t_terrain_type_properties_base const k_dirt[] = {
			t_terrain_type_properties_base(k_dirt_1_name, k_dirt_1_description),
			t_terrain_type_properties_base(k_dirt_2_name, k_dirt_2_description)
		};
		static t_terrain_type_properties_base const k_subterranean[] = {
			t_terrain_type_properties_base(k_subterranean_1_name, k_subterranean_1_description),
			t_terrain_type_properties_base(k_subterranean_2_name, k_subterranean_2_description)
		};
		static t_terrain_type_properties_base const k_river[] = {
			t_terrain_type_properties_base(k_water_river_name, k_water_river_description)
		};
		static t_terrain_type_properties_base const k_lava[] = {
			t_terrain_type_properties_base(k_lava_river_name, k_lava_river_description)
		};
		static t_terrain_type_properties_base const k_ice[] = {
			t_terrain_type_properties_base(k_ice_river_name, k_ice_river_description)
		};
		static t_terrain_type_properties_base const k_special_all[] = {
			t_terrain_type_properties_base(k_special_all_name, k_special_all_description)
		};
		static t_terrain_type_properties_base const k_special_life[] = {
			t_terrain_type_properties_base(k_special_life_name, k_special_life_description)
		};
		static t_terrain_type_properties_base const k_special_order[] = {
			t_terrain_type_properties_base(k_special_order_name, k_special_order_description)
		};
		static t_terrain_type_properties_base const k_special_death[] = {
			t_terrain_type_properties_base(k_special_death_name, k_special_death_description)
		};
		static t_terrain_type_properties_base const k_special_chaos[] = {
			t_terrain_type_properties_base(k_special_chaos_name, k_special_chaos_description)
		};
		static t_terrain_type_properties_base const k_special_nature[] = {
			t_terrain_type_properties_base(k_special_nature_name, k_special_nature_description)
		};
		static t_terrain_type_properties_base const k_special_combat[] = {
			t_terrain_type_properties_base(k_special_combat_name, k_special_combat_description)
		};
		static t_terrain_type_properties const k_terrain_properties_array[k_terrain_count] = {
			t_terrain_type_properties(k_terrain_water, k_water),
			t_terrain_type_properties(k_terrain_grass, k_grass),
			t_terrain_type_properties(k_terrain_rough, k_rough),
			t_terrain_type_properties(k_terrain_swamp, k_swamp),
			t_terrain_type_properties(k_terrain_volcanic, k_volcanic),
			t_terrain_type_properties(k_terrain_snow, k_snow),
			t_terrain_type_properties(k_terrain_sand, k_sand),
			t_terrain_type_properties(k_terrain_dirt, k_dirt),
			t_terrain_type_properties(k_terrain_subterranean, k_subterranean),
			t_terrain_type_properties(k_terrain_water, k_river),
			t_terrain_type_properties(k_terrain_volcanic, k_lava),
			t_terrain_type_properties(k_terrain_snow, k_ice),
			t_terrain_type_properties(k_terrain_grass, k_special_all),
			t_terrain_type_properties(k_terrain_grass, k_special_life),
			t_terrain_type_properties(k_terrain_grass, k_special_order),
			t_terrain_type_properties(k_terrain_volcanic, k_special_death),
			t_terrain_type_properties(k_terrain_volcanic, k_special_chaos),
			t_terrain_type_properties(k_terrain_grass, k_special_nature),
			t_terrain_type_properties(k_terrain_grass, k_special_combat)
		};

		return k_terrain_properties_array;
	}

	inline t_terrain_type_properties const& get_terrain_type_properties(t_terrain_type terrain)
	{
		assert(terrain >= 0 && terrain < k_terrain_count);

		static t_terrain_type_properties_array& properties_array = get_terrain_type_properties_array();

		return properties_array[terrain];
	}
}

t_terrain_type get_basic_terrain(t_terrain_type terrain)
{
	return get_terrain_type_properties(terrain).basic_terrain;
}

std::string const& get_terrain_type_name(t_terrain_type terrain, int subtype)
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	assert(subtype >= 0 && subtype < get_terrain_subtype_count(terrain));
	return get_terrain_type_properties(terrain).subtypes[subtype].name;
}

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

		static t_terrain_type_properties_base const k_properties_array[k_road_type_count] = {
			t_terrain_type_properties_base(k_no_road_name, k_no_road_description),
			t_terrain_type_properties_base(k_road_1_name, k_road_1_description),
			t_terrain_type_properties_base(k_road_2_name, k_road_2_description),
			t_terrain_type_properties_base(k_road_3_name, k_road_3_description)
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
			t_terrain_type_properties_base(k_no_rock_name, k_no_rock_description),
			t_terrain_type_properties_base(k_cave_rock_name, k_cave_rock_description),
			t_terrain_type_properties_base(k_stone_rock_name, k_stone_rock_description)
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
