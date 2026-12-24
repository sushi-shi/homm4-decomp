#include "precompiled.h"

#include "building_traits.h"

#include <stdlib.h>
#include <string.h>

#include "creature_traits.h"
#include "pointer_cache.h"
#include "table.h"
#include "va.h"

namespace
{
	DATA(0x00aa1530)
	t_building_traits k_building_traits[k_town_type_count][k_town_building_count];

	DATA(0x00aa1528)
	t_pointer_cache<t_table> g_building_table("buildings");
}

DATA(0x00a5b5c8)
static char const* const k_town_image_keywords[k_town_image_level_count] = {
	"village",
	"fort",
	"citadel",
	"castle",
};

DATA(0x00a5b5d8)
static char const* const k_town_model_names[k_town_type_count][k_town_image_level_count][k_two_way_facing_count] = {
	{
		{ "castle.haven.village", "castle.haven.village R" },
		{ "castle.haven.fort", "castle.haven.fort R" },
		{ "castle.haven.citadel", "castle.haven.citadel R" },
		{ "castle.haven.castle", "castle.haven.castle R" },
	},
	{
		{ "castle.academy.village", "castle.academy.village R" },
		{ "castle.academy.fort", "castle.academy.fort R" },
		{ "castle.academy.citadel", "castle.academy.citadel R" },
		{ "castle.academy.castle", "castle.academy.castle R" },
	},
	{
		{ "castle.necropolis.village", "castle.necropolis.village R" },
		{ "castle.necropolis.fort", "castle.necropolis.fort R" },
		{ "castle.necropolis.citadel", "castle.necropolis.citadel R" },
		{ "castle.necropolis.castle", "castle.necropolis.castle R" },
	},
	{
		{ "castle.asylum.village", "castle.asylum.village R" },
		{ "castle.asylum.fort", "castle.asylum.fort R" },
		{ "castle.asylum.citadel", "castle.asylum.citadel R" },
		{ "castle.asylum.castle", "castle.asylum.castle R" },
	},
	{
		{ "castle.preserve.village", "castle.preserve.village R" },
		{ "castle.preserve.fort", "castle.preserve.fort R" },
		{ "castle.preserve.citadel", "castle.preserve.citadel R" },
		{ "castle.preserve.castle", "castle.preserve.castle R" },
	},
	{
		{ "castle.stronghold.village", "castle.stronghold.village R" },
		{ "castle.stronghold.fort", "castle.stronghold.fort R" },
		{ "castle.stronghold.citadel", "castle.stronghold.citadel R" },
		{ "castle.stronghold.castle", "castle.stronghold.castle R" },
	},
};

namespace
{
	// The name of a building in the table of buildings, which is also that of its layer in the picture of the town.
	struct t_layout_layer_name
	{
		t_town_building building;
		char const*     name;
	};

	DATA(0x0097dcf8)
	t_layout_layer_name const k_common_layer_names[] = {
		{ k_building_village_hall, "village hall" },
		{ k_building_town_hall, "town hall" },
		{ k_building_city_hall, "city hall" },
		{ k_building_fort, "fort" },
		{ k_building_citadel, "citadel" },
		{ k_building_castle, "castle" },
		{ k_building_shipyard, "shipyard" },
		{ k_building_caravan, "caravan" },
		{ k_building_prison, "prison" },
		{ k_building_tavern, "tavern" },
		{ k_building_blacksmith, "blacksmith" },
		{ k_building_grail, "grail" },
	};
	int const k_common_layer_count = sizeof(k_common_layer_names) / sizeof(k_common_layer_names[0]);

	DATA(0x0097dd58)
	t_layout_layer_name const k_life_layer_names[] = {
		{ k_building_mage_guild_1, "mage guild 1" },
		{ k_building_mage_guild_2, "mage guild 2" },
		{ k_building_mage_guild_3, "mage guild 3" },
		{ k_building_mage_guild_4, "mage guild 4" },
		{ k_building_mage_guild_5, "mage guild 5" },
		{ k_building_library_1, "nature library" },
		{ k_building_library_2, "order library" },
		{ k_building_seminary, "seminary" },
		{ k_building_stables, "stables" },
		{ k_building_abbey, "abbey" },
		{ k_building_dwelling_1, "squire guild" },
		{ k_building_dwelling_2, "archery range" },
		{ k_building_dwelling_3, "guardhouse" },
		{ k_building_dwelling_4, "ballista works" },
		{ k_building_dwelling_5, "barracks" },
		{ k_building_dwelling_6, "monastary" },
		{ k_building_dwelling_7, "knight chapter" },
		{ k_building_dwelling_8, "altar of light" },
	};
	int const k_life_layer_count = sizeof(k_life_layer_names) / sizeof(k_life_layer_names[0]);

	DATA(0x0097dde8)
	t_layout_layer_name const k_order_layer_names[] = {
		{ k_building_mage_guild_1, "mage guild 1" },
		{ k_building_mage_guild_2, "mage guild 2" },
		{ k_building_mage_guild_3, "mage guild 3" },
		{ k_building_mage_guild_4, "mage guild 4" },
		{ k_building_mage_guild_5, "mage guild 5" },
		{ k_building_library_1, "life library" },
		{ k_building_library_2, "death library" },
		{ k_building_university, "university" },
		{ k_building_treasury, "treasury" },
		{ k_building_dwelling_1, "dwarven mines" },
		{ k_building_dwelling_2, "halfling burrow" },
		{ k_building_dwelling_3, "golem factory" },
		{ k_building_dwelling_4, "mage tower" },
		{ k_building_dwelling_5, "golden pavilion" },
		{ k_building_dwelling_6, "altar of wishes" },
		{ k_building_dwelling_7, "dragon factory" },
		{ k_building_dwelling_8, "cloud castle" },
	};
	int const k_order_layer_count = sizeof(k_order_layer_names) / sizeof(k_order_layer_names[0]);

	DATA(0x0097de70)
	t_layout_layer_name const k_death_layer_names[] = {
		{ k_building_mage_guild_1, "mage guild 1" },
		{ k_building_mage_guild_2, "mage guild 2" },
		{ k_building_mage_guild_3, "mage guild 3" },
		{ k_building_mage_guild_4, "mage guild 4" },
		{ k_building_mage_guild_5, "mage guild 5" },
		{ k_building_library_1, "order library" },
		{ k_building_library_2, "chaos library" },
		{ k_building_skeleton_transformer, "skeleton transformer" },
		{ k_building_necromancy_amplifier, "necromancy amplifier" },
		{ k_building_dwelling_1, "cemetery" },
		{ k_building_dwelling_2, "torture chamber" },
		{ k_building_dwelling_3, "barrow mound" },
		{ k_building_dwelling_4, "kennels" },
		{ k_building_dwelling_5, "mansion" },
		{ k_building_dwelling_6, "spawn pit" },
		{ k_building_dwelling_7, "dragon graveyard" },
		{ k_building_dwelling_8, "temple of the damned" },
	};
	int const k_death_layer_count = sizeof(k_death_layer_names) / sizeof(k_death_layer_names[0]);

	DATA(0x0097def8)
	t_layout_layer_name const k_chaos_layer_names[] = {
		{ k_building_mage_guild_1, "mage guild 1" },
		{ k_building_mage_guild_2, "mage guild 2" },
		{ k_building_mage_guild_3, "mage guild 3" },
		{ k_building_mage_guild_4, "mage guild 4" },
		{ k_building_mage_guild_5, "mage guild 5" },
		{ k_building_library_1, "death library" },
		{ k_building_library_2, "nature library" },
		{ k_building_academy, "academy" },
		{ k_building_training_grounds, "training grounds" },
		{ k_building_mana_vortex, "mana vortex" },
		{ k_building_dwelling_1, "bandit gen" },
		{ k_building_dwelling_2, "orc camp" },
		{ k_building_dwelling_3, "statuary garden" },
		{ k_building_dwelling_4, "labyrinth" },
		{ k_building_dwelling_5, "nightmare" },
		{ k_building_dwelling_6, "lava tube" },
		{ k_building_dwelling_7, "hydra pond" },
		{ k_building_dwelling_8, "dragon cave" },
	};
	int const k_chaos_layer_count = sizeof(k_chaos_layer_names) / sizeof(k_chaos_layer_names[0]);

	DATA(0x0097df88)
	t_layout_layer_name const k_nature_layer_names[] = {
		{ k_building_mage_guild_1, "mage guild 1" },
		{ k_building_mage_guild_2, "mage guild 2" },
		{ k_building_mage_guild_3, "mage guild 3" },
		{ k_building_mage_guild_4, "mage guild 4" },
		{ k_building_mage_guild_5, "mage guild 5" },
		{ k_building_library_1, "chaos library" },
		{ k_building_library_2, "life library" },
		{ k_building_creature_portal, "creature portal" },
		{ k_building_rainbow, "rainbow" },
		{ k_building_grove, "grove" },
		{ k_building_dwelling_1, "wolf den" },
		{ k_building_dwelling_2, "fae trees" },
		{ k_building_dwelling_3, "tiger den" },
		{ k_building_dwelling_4, "homestead" },
		{ k_building_dwelling_5, "griffin cliffs" },
		{ k_building_dwelling_6, "unicorn glade" },
		{ k_building_dwelling_7, "funeral pyre" },
		{ k_building_dwelling_8, "magic forest" },
	};
	int const k_nature_layer_count = sizeof(k_nature_layer_names) / sizeof(k_nature_layer_names[0]);

	DATA(0x0097e018)
	t_layout_layer_name const k_might_layer_names[] = {
		{ k_building_breeding_pit, "breeding pit" },
		{ k_building_magic_dampener, "magic dampener" },
		{ k_building_arena, "arena" },
		{ k_building_training_grounds, "training grounds" },
		{ k_building_dwelling_1, "berserker" },
		{ k_building_dwelling_2, "centaur stables" },
		{ k_building_dwelling_3, "nomad camp" },
		{ k_building_dwelling_4, "harpy nest" },
		{ k_building_dwelling_5, "ogre fort" },
		{ k_building_dwelling_6, "cyclops cave" },
		{ k_building_dwelling_7, "cliff nest" },
		{ k_building_dwelling_8, "behemoth crag" },
	};
	int const k_might_layer_count = sizeof(k_might_layer_names) / sizeof(k_might_layer_names[0]);

	// Those that a creature portal can bring.
	DATA(0x0097e078)
	t_creature_type const k_portal_creatures[] = {
		k_creature_leprechaun,
		k_creature_satyr,
		k_creature_air_elemental,
		k_creature_earth_elemental,
		k_creature_fire_elemental,
		k_creature_water_elemental,
		k_creature_waspwort,
		k_creature_mantis,
	};
	int const k_portal_creature_count = sizeof(k_portal_creatures) / sizeof(k_portal_creatures[0]);

	int const k_name_column = 1;
	int const k_cost_column = 2;
	int const k_help_column = 9;
}

VA(0x0059f950, 0x235)
std::vector<t_creature_type> const& get_portal_creature_types()
{
	DATA(0x00aa1510)
	static std::vector<t_creature_type> s_portal_types;
	DATA(0x00aa59b8)
	static bool s_portal_initialized = false;

	if (!s_portal_initialized)
	{
		s_portal_initialized = true;
		for (unsigned int i = 0; i < k_portal_creature_count; i++)
			s_portal_types.push_back(k_portal_creatures[i]);
	}
	return s_portal_types;
}

static void init_layer_names();
static void init_layer_names(t_town_type town, t_layout_layer_name const* names, int count);
static void read_traits();
static void set_creature_dwellings();

VA(0x0059fbb0, 0x2d)
t_building_traits const& get_traits(t_town_type town, t_town_building building)
{
	read_traits();
	return k_building_traits[town][building];
}

// 0 if the town has no building of this name.
static t_building_traits* find_traits(t_town_type town, std::string const& name)
{
	for (int i = 0; i < k_town_building_count; i++)
	{
		if (k_building_traits[town][i].layer_name != 0 && _strcmpi(k_building_traits[town][i].layer_name, name.c_str()) == 0)
			return &k_building_traits[town][i];
	}
	return 0;
}

// The table has a block of rows for each kind of town, with empty rows between the blocks.
VA(0x0059fbe0, 0x2f0)
static void read_traits()
{
	DATA(0x00aa59b9)
	static bool s_traits_read = false;

	if (s_traits_read)
		return;
	s_traits_read = true;
	init_layer_names();

	t_cached_ptr<t_table> table = g_building_table.get();
	std::string           keyword;
	bool                  in_block = false;
	int                   town = 0;
	t_table::iterator     row = table->begin();

	for (row++; row != table->end(); row++)
	{
		if (row->size() == 0)
			continue;
		keyword = row->front();
		if (keyword.empty())
		{
			if (in_block)
			{
				in_block = false;
				town++;
				if (town == k_town_type_count)
					break;
			}
			continue;
		}
		in_block = true;

		t_building_traits* traits = find_traits(t_town_type(town), keyword);

		if (traits == 0)
			continue;
		traits->name = (*row)[k_name_column];
		for (int i = 0; i < k_material_count; i++)
			traits->cost[i] = atoi((*row)[k_cost_column + i].c_str());
		traits->help_text = (*row)[k_help_column];
		traits->creature = k_creature_none;
	}
	set_creature_dwellings();
}

static void init_layer_names()
{
	int town;
	int building;

	// Retail bug: the second loop counts towns instead of buildings. Nothing has a name yet, so it does no harm.
	for (town = 0; town < k_town_type_count; town++)
	{
		for (building = 0; building < k_town_type_count; building++)
			k_building_traits[town][building].layer_name = 0;
	}
	for (town = 0; town < k_town_type_count; town++)
		init_layer_names(t_town_type(town), k_common_layer_names, k_common_layer_count);
	init_layer_names(k_town_life, k_life_layer_names, k_life_layer_count);
	init_layer_names(k_town_order, k_order_layer_names, k_order_layer_count);
	init_layer_names(k_town_death, k_death_layer_names, k_death_layer_count);
	init_layer_names(k_town_chaos, k_chaos_layer_names, k_chaos_layer_count);
	init_layer_names(k_town_nature, k_nature_layer_names, k_nature_layer_count);
	init_layer_names(k_town_might, k_might_layer_names, k_might_layer_count);
}

VA(0x0059fed0, 0x43)
static void init_layer_names(t_town_type town, t_layout_layer_name const* names, int count)
{
	while (count--)
	{
		k_building_traits[town][names->building].layer_name = names->name;
		names++;
	}
}

VA(0x0059ff20, 0x46)
static void set_creature_dwellings()
{
	for (int i = 0; i < k_creature_count; i++)
	{
		t_creature_traits const& traits = get_traits(t_creature_type(i));
		t_town_type              town = traits.alignment;
		t_town_building          dwelling = traits.dwelling;

		if (town == k_town_neutral || dwelling == k_building_none)
			continue;
		k_building_traits[town][dwelling].creature = t_creature_type(i);
	}
}

VA(0x0059ff70, 0xc)
char const* get_town_image_keyword(t_town_image_level level)
{
	return k_town_image_keywords[level];
}

VA(0x0059ff80, 0x1a)
char const* get_town_model_name(t_town_type town, t_town_image_level level, t_two_way_facing facing)
{
	return k_town_model_names[town][level][facing];
}
