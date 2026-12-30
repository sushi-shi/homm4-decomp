#include "va.h"

#include "editor_building_traits.h"

namespace
{
	struct t_editor_building_traits
	{
		t_town_building base_building;
		t_town_building alternative_building;
	}; // SIZE(t_editor_building_traits, 0x8)

	// The same for all kinds of towns. Each building stands below the one that it needs, as the
	// page of the buildings shows them:
	//
	//   town hall             fort                 mage guild 1
	//     +- city hall          +- citadel           +- mage guild 2
	//                               +- castle        |    +- 3 -- 4 -- 5
	//                                                +- library 1
	//                                                +- library 2
	//
	// A town can have only one dwelling of each of these pairs: 3 and 4, 5 and 6, 7 and 8. What is
	// not named here needs and excludes nothing.
	//
	// Evidence: all six rows at 0x741268 are identical. Both readers still index by town.
	t_editor_building_traits const k_traits[k_town_type_count][k_town_building_count] = {
		{
			// k_town_life
			{ k_building_none, k_building_none }, // k_building_village_hall
			{ k_building_none, k_building_none }, // k_building_town_hall
			{ k_building_town_hall, k_building_none }, // k_building_city_hall
			{ k_building_none, k_building_none }, // k_building_fort
			{ k_building_fort, k_building_none }, // k_building_citadel
			{ k_building_citadel, k_building_none }, // k_building_castle
			{ k_building_none, k_building_none }, // k_building_shipyard
			{ k_building_none, k_building_none }, // k_building_caravan
			{ k_building_none, k_building_none }, // k_building_prison
			{ k_building_none, k_building_none }, // k_building_tavern
			{ k_building_none, k_building_none }, // k_building_blacksmith
			{ k_building_none, k_building_none }, // k_building_grail
			{ k_building_none, k_building_none }, // k_building_dwelling_1
			{ k_building_none, k_building_none }, // k_building_dwelling_2
			{ k_building_none, k_building_dwelling_4 }, // k_building_dwelling_3
			{ k_building_none, k_building_dwelling_3 }, // k_building_dwelling_4
			{ k_building_none, k_building_dwelling_6 }, // k_building_dwelling_5
			{ k_building_none, k_building_dwelling_5 }, // k_building_dwelling_6
			{ k_building_none, k_building_dwelling_8 }, // k_building_dwelling_7
			{ k_building_none, k_building_dwelling_7 }, // k_building_dwelling_8
			{ k_building_none, k_building_none }, // k_building_mage_guild_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_mage_guild_2
			{ k_building_mage_guild_2, k_building_none }, // k_building_mage_guild_3
			{ k_building_mage_guild_3, k_building_none }, // k_building_mage_guild_4
			{ k_building_mage_guild_4, k_building_none }, // k_building_mage_guild_5
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_2
			{ k_building_none, k_building_none }, // k_building_seminary
			{ k_building_none, k_building_none }, // k_building_stables
			{ k_building_none, k_building_none }, // k_building_abbey
			{ k_building_none, k_building_none }, // k_building_university
			{ k_building_none, k_building_none }, // k_building_treasury
			{ k_building_none, k_building_none }, // k_building_skeleton_transformer
			{ k_building_none, k_building_none }, // k_building_necromancy_amplifier
			{ k_building_none, k_building_none }, // k_building_academy
			{ k_building_none, k_building_none }, // k_building_training_grounds
			{ k_building_none, k_building_none }, // k_building_mana_vortex
			{ k_building_none, k_building_none }, // k_building_creature_portal
			{ k_building_none, k_building_none }, // k_building_rainbow
			{ k_building_none, k_building_none }, // k_building_grove
			{ k_building_none, k_building_none }, // k_building_breeding_pit
			{ k_building_none, k_building_none }, // k_building_magic_dampener
			{ k_building_none, k_building_none }, // k_building_arena
		},
		{
			// k_town_order
			{ k_building_none, k_building_none }, // k_building_village_hall
			{ k_building_none, k_building_none }, // k_building_town_hall
			{ k_building_town_hall, k_building_none }, // k_building_city_hall
			{ k_building_none, k_building_none }, // k_building_fort
			{ k_building_fort, k_building_none }, // k_building_citadel
			{ k_building_citadel, k_building_none }, // k_building_castle
			{ k_building_none, k_building_none }, // k_building_shipyard
			{ k_building_none, k_building_none }, // k_building_caravan
			{ k_building_none, k_building_none }, // k_building_prison
			{ k_building_none, k_building_none }, // k_building_tavern
			{ k_building_none, k_building_none }, // k_building_blacksmith
			{ k_building_none, k_building_none }, // k_building_grail
			{ k_building_none, k_building_none }, // k_building_dwelling_1
			{ k_building_none, k_building_none }, // k_building_dwelling_2
			{ k_building_none, k_building_dwelling_4 }, // k_building_dwelling_3
			{ k_building_none, k_building_dwelling_3 }, // k_building_dwelling_4
			{ k_building_none, k_building_dwelling_6 }, // k_building_dwelling_5
			{ k_building_none, k_building_dwelling_5 }, // k_building_dwelling_6
			{ k_building_none, k_building_dwelling_8 }, // k_building_dwelling_7
			{ k_building_none, k_building_dwelling_7 }, // k_building_dwelling_8
			{ k_building_none, k_building_none }, // k_building_mage_guild_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_mage_guild_2
			{ k_building_mage_guild_2, k_building_none }, // k_building_mage_guild_3
			{ k_building_mage_guild_3, k_building_none }, // k_building_mage_guild_4
			{ k_building_mage_guild_4, k_building_none }, // k_building_mage_guild_5
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_2
			{ k_building_none, k_building_none }, // k_building_seminary
			{ k_building_none, k_building_none }, // k_building_stables
			{ k_building_none, k_building_none }, // k_building_abbey
			{ k_building_none, k_building_none }, // k_building_university
			{ k_building_none, k_building_none }, // k_building_treasury
			{ k_building_none, k_building_none }, // k_building_skeleton_transformer
			{ k_building_none, k_building_none }, // k_building_necromancy_amplifier
			{ k_building_none, k_building_none }, // k_building_academy
			{ k_building_none, k_building_none }, // k_building_training_grounds
			{ k_building_none, k_building_none }, // k_building_mana_vortex
			{ k_building_none, k_building_none }, // k_building_creature_portal
			{ k_building_none, k_building_none }, // k_building_rainbow
			{ k_building_none, k_building_none }, // k_building_grove
			{ k_building_none, k_building_none }, // k_building_breeding_pit
			{ k_building_none, k_building_none }, // k_building_magic_dampener
			{ k_building_none, k_building_none }, // k_building_arena
		},
		{
			// k_town_death
			{ k_building_none, k_building_none }, // k_building_village_hall
			{ k_building_none, k_building_none }, // k_building_town_hall
			{ k_building_town_hall, k_building_none }, // k_building_city_hall
			{ k_building_none, k_building_none }, // k_building_fort
			{ k_building_fort, k_building_none }, // k_building_citadel
			{ k_building_citadel, k_building_none }, // k_building_castle
			{ k_building_none, k_building_none }, // k_building_shipyard
			{ k_building_none, k_building_none }, // k_building_caravan
			{ k_building_none, k_building_none }, // k_building_prison
			{ k_building_none, k_building_none }, // k_building_tavern
			{ k_building_none, k_building_none }, // k_building_blacksmith
			{ k_building_none, k_building_none }, // k_building_grail
			{ k_building_none, k_building_none }, // k_building_dwelling_1
			{ k_building_none, k_building_none }, // k_building_dwelling_2
			{ k_building_none, k_building_dwelling_4 }, // k_building_dwelling_3
			{ k_building_none, k_building_dwelling_3 }, // k_building_dwelling_4
			{ k_building_none, k_building_dwelling_6 }, // k_building_dwelling_5
			{ k_building_none, k_building_dwelling_5 }, // k_building_dwelling_6
			{ k_building_none, k_building_dwelling_8 }, // k_building_dwelling_7
			{ k_building_none, k_building_dwelling_7 }, // k_building_dwelling_8
			{ k_building_none, k_building_none }, // k_building_mage_guild_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_mage_guild_2
			{ k_building_mage_guild_2, k_building_none }, // k_building_mage_guild_3
			{ k_building_mage_guild_3, k_building_none }, // k_building_mage_guild_4
			{ k_building_mage_guild_4, k_building_none }, // k_building_mage_guild_5
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_2
			{ k_building_none, k_building_none }, // k_building_seminary
			{ k_building_none, k_building_none }, // k_building_stables
			{ k_building_none, k_building_none }, // k_building_abbey
			{ k_building_none, k_building_none }, // k_building_university
			{ k_building_none, k_building_none }, // k_building_treasury
			{ k_building_none, k_building_none }, // k_building_skeleton_transformer
			{ k_building_none, k_building_none }, // k_building_necromancy_amplifier
			{ k_building_none, k_building_none }, // k_building_academy
			{ k_building_none, k_building_none }, // k_building_training_grounds
			{ k_building_none, k_building_none }, // k_building_mana_vortex
			{ k_building_none, k_building_none }, // k_building_creature_portal
			{ k_building_none, k_building_none }, // k_building_rainbow
			{ k_building_none, k_building_none }, // k_building_grove
			{ k_building_none, k_building_none }, // k_building_breeding_pit
			{ k_building_none, k_building_none }, // k_building_magic_dampener
			{ k_building_none, k_building_none }, // k_building_arena
		},
		{
			// k_town_chaos
			{ k_building_none, k_building_none }, // k_building_village_hall
			{ k_building_none, k_building_none }, // k_building_town_hall
			{ k_building_town_hall, k_building_none }, // k_building_city_hall
			{ k_building_none, k_building_none }, // k_building_fort
			{ k_building_fort, k_building_none }, // k_building_citadel
			{ k_building_citadel, k_building_none }, // k_building_castle
			{ k_building_none, k_building_none }, // k_building_shipyard
			{ k_building_none, k_building_none }, // k_building_caravan
			{ k_building_none, k_building_none }, // k_building_prison
			{ k_building_none, k_building_none }, // k_building_tavern
			{ k_building_none, k_building_none }, // k_building_blacksmith
			{ k_building_none, k_building_none }, // k_building_grail
			{ k_building_none, k_building_none }, // k_building_dwelling_1
			{ k_building_none, k_building_none }, // k_building_dwelling_2
			{ k_building_none, k_building_dwelling_4 }, // k_building_dwelling_3
			{ k_building_none, k_building_dwelling_3 }, // k_building_dwelling_4
			{ k_building_none, k_building_dwelling_6 }, // k_building_dwelling_5
			{ k_building_none, k_building_dwelling_5 }, // k_building_dwelling_6
			{ k_building_none, k_building_dwelling_8 }, // k_building_dwelling_7
			{ k_building_none, k_building_dwelling_7 }, // k_building_dwelling_8
			{ k_building_none, k_building_none }, // k_building_mage_guild_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_mage_guild_2
			{ k_building_mage_guild_2, k_building_none }, // k_building_mage_guild_3
			{ k_building_mage_guild_3, k_building_none }, // k_building_mage_guild_4
			{ k_building_mage_guild_4, k_building_none }, // k_building_mage_guild_5
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_2
			{ k_building_none, k_building_none }, // k_building_seminary
			{ k_building_none, k_building_none }, // k_building_stables
			{ k_building_none, k_building_none }, // k_building_abbey
			{ k_building_none, k_building_none }, // k_building_university
			{ k_building_none, k_building_none }, // k_building_treasury
			{ k_building_none, k_building_none }, // k_building_skeleton_transformer
			{ k_building_none, k_building_none }, // k_building_necromancy_amplifier
			{ k_building_none, k_building_none }, // k_building_academy
			{ k_building_none, k_building_none }, // k_building_training_grounds
			{ k_building_none, k_building_none }, // k_building_mana_vortex
			{ k_building_none, k_building_none }, // k_building_creature_portal
			{ k_building_none, k_building_none }, // k_building_rainbow
			{ k_building_none, k_building_none }, // k_building_grove
			{ k_building_none, k_building_none }, // k_building_breeding_pit
			{ k_building_none, k_building_none }, // k_building_magic_dampener
			{ k_building_none, k_building_none }, // k_building_arena
		},
		{
			// k_town_nature
			{ k_building_none, k_building_none }, // k_building_village_hall
			{ k_building_none, k_building_none }, // k_building_town_hall
			{ k_building_town_hall, k_building_none }, // k_building_city_hall
			{ k_building_none, k_building_none }, // k_building_fort
			{ k_building_fort, k_building_none }, // k_building_citadel
			{ k_building_citadel, k_building_none }, // k_building_castle
			{ k_building_none, k_building_none }, // k_building_shipyard
			{ k_building_none, k_building_none }, // k_building_caravan
			{ k_building_none, k_building_none }, // k_building_prison
			{ k_building_none, k_building_none }, // k_building_tavern
			{ k_building_none, k_building_none }, // k_building_blacksmith
			{ k_building_none, k_building_none }, // k_building_grail
			{ k_building_none, k_building_none }, // k_building_dwelling_1
			{ k_building_none, k_building_none }, // k_building_dwelling_2
			{ k_building_none, k_building_dwelling_4 }, // k_building_dwelling_3
			{ k_building_none, k_building_dwelling_3 }, // k_building_dwelling_4
			{ k_building_none, k_building_dwelling_6 }, // k_building_dwelling_5
			{ k_building_none, k_building_dwelling_5 }, // k_building_dwelling_6
			{ k_building_none, k_building_dwelling_8 }, // k_building_dwelling_7
			{ k_building_none, k_building_dwelling_7 }, // k_building_dwelling_8
			{ k_building_none, k_building_none }, // k_building_mage_guild_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_mage_guild_2
			{ k_building_mage_guild_2, k_building_none }, // k_building_mage_guild_3
			{ k_building_mage_guild_3, k_building_none }, // k_building_mage_guild_4
			{ k_building_mage_guild_4, k_building_none }, // k_building_mage_guild_5
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_2
			{ k_building_none, k_building_none }, // k_building_seminary
			{ k_building_none, k_building_none }, // k_building_stables
			{ k_building_none, k_building_none }, // k_building_abbey
			{ k_building_none, k_building_none }, // k_building_university
			{ k_building_none, k_building_none }, // k_building_treasury
			{ k_building_none, k_building_none }, // k_building_skeleton_transformer
			{ k_building_none, k_building_none }, // k_building_necromancy_amplifier
			{ k_building_none, k_building_none }, // k_building_academy
			{ k_building_none, k_building_none }, // k_building_training_grounds
			{ k_building_none, k_building_none }, // k_building_mana_vortex
			{ k_building_none, k_building_none }, // k_building_creature_portal
			{ k_building_none, k_building_none }, // k_building_rainbow
			{ k_building_none, k_building_none }, // k_building_grove
			{ k_building_none, k_building_none }, // k_building_breeding_pit
			{ k_building_none, k_building_none }, // k_building_magic_dampener
			{ k_building_none, k_building_none }, // k_building_arena
		},
		{
			// k_town_might
			{ k_building_none, k_building_none }, // k_building_village_hall
			{ k_building_none, k_building_none }, // k_building_town_hall
			{ k_building_town_hall, k_building_none }, // k_building_city_hall
			{ k_building_none, k_building_none }, // k_building_fort
			{ k_building_fort, k_building_none }, // k_building_citadel
			{ k_building_citadel, k_building_none }, // k_building_castle
			{ k_building_none, k_building_none }, // k_building_shipyard
			{ k_building_none, k_building_none }, // k_building_caravan
			{ k_building_none, k_building_none }, // k_building_prison
			{ k_building_none, k_building_none }, // k_building_tavern
			{ k_building_none, k_building_none }, // k_building_blacksmith
			{ k_building_none, k_building_none }, // k_building_grail
			{ k_building_none, k_building_none }, // k_building_dwelling_1
			{ k_building_none, k_building_none }, // k_building_dwelling_2
			{ k_building_none, k_building_dwelling_4 }, // k_building_dwelling_3
			{ k_building_none, k_building_dwelling_3 }, // k_building_dwelling_4
			{ k_building_none, k_building_dwelling_6 }, // k_building_dwelling_5
			{ k_building_none, k_building_dwelling_5 }, // k_building_dwelling_6
			{ k_building_none, k_building_dwelling_8 }, // k_building_dwelling_7
			{ k_building_none, k_building_dwelling_7 }, // k_building_dwelling_8
			{ k_building_none, k_building_none }, // k_building_mage_guild_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_mage_guild_2
			{ k_building_mage_guild_2, k_building_none }, // k_building_mage_guild_3
			{ k_building_mage_guild_3, k_building_none }, // k_building_mage_guild_4
			{ k_building_mage_guild_4, k_building_none }, // k_building_mage_guild_5
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_1
			{ k_building_mage_guild_1, k_building_none }, // k_building_library_2
			{ k_building_none, k_building_none }, // k_building_seminary
			{ k_building_none, k_building_none }, // k_building_stables
			{ k_building_none, k_building_none }, // k_building_abbey
			{ k_building_none, k_building_none }, // k_building_university
			{ k_building_none, k_building_none }, // k_building_treasury
			{ k_building_none, k_building_none }, // k_building_skeleton_transformer
			{ k_building_none, k_building_none }, // k_building_necromancy_amplifier
			{ k_building_none, k_building_none }, // k_building_academy
			{ k_building_none, k_building_none }, // k_building_training_grounds
			{ k_building_none, k_building_none }, // k_building_mana_vortex
			{ k_building_none, k_building_none }, // k_building_creature_portal
			{ k_building_none, k_building_none }, // k_building_rainbow
			{ k_building_none, k_building_none }, // k_building_grove
			{ k_building_none, k_building_none }, // k_building_breeding_pit
			{ k_building_none, k_building_none }, // k_building_magic_dampener
			{ k_building_none, k_building_none }, // k_building_arena
		},
	};
}

VA(0x0056e770, 0x19)
t_town_building get_base_building(t_town_type town, t_town_building building)
{
	return k_traits[town][building].base_building;
}

VA(0x0056e790, 0x19)
t_town_building get_alternative_building(t_town_type town, t_town_building building)
{
	return k_traits[town][building].alternative_building;
}
