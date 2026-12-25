// The buildings of the towns. A number can stand for another building in each kind of town.
#ifndef TOWN_BUILDING_H
#define TOWN_BUILDING_H

// Evidence: the names are those of the lists of names in building_traits.cpp (0x0097dcf8 and
// following). A dwelling and a library have another name in each list.
enum t_town_building
{
	k_building_none = -1,
	k_building_village_hall,
	k_building_town_hall,
	k_building_city_hall,
	k_building_fort,
	k_building_citadel,
	k_building_castle,
	k_building_shipyard,
	k_building_caravan,
	k_building_prison,
	k_building_tavern,
	k_building_blacksmith, // each kind of town shows another name, such as Alchemist's Shop
	k_building_grail,      // here too: Holy Avatar, Great Library and so on
	k_building_dwelling_1, // the dwellings, two for each level of creatures
	k_building_dwelling_2,
	k_building_dwelling_3,
	k_building_dwelling_4,
	k_building_dwelling_5,
	k_building_dwelling_6,
	k_building_dwelling_7,
	k_building_dwelling_8,
	k_building_mage_guild_1, // the game shows Holy Cathedral, Institute of Magic and so on
	k_building_mage_guild_2,
	k_building_mage_guild_3,
	k_building_mage_guild_4,
	k_building_mage_guild_5,
	k_building_library_1, // for the magic of the two neighboring alignments
	k_building_library_2,
	k_building_seminary, // from here on a building belongs to one or two kinds of towns
	k_building_stables,
	k_building_abbey,
	k_building_university,
	k_building_treasury,
	k_building_skeleton_transformer, // the game shows it as Undead Transformer
	k_building_necromancy_amplifier,
	k_building_academy,          // the game shows it as Battle Academy
	k_building_training_grounds, // Thieves Gauntlet for Chaos, Wrestling Pits for Might
	k_building_mana_vortex,
	k_building_creature_portal,
	k_building_rainbow,
	k_building_grove,        // the game shows it as Sacred Grove
	k_building_breeding_pit, // the game shows it as Breeding Pens
	k_building_magic_dampener,
	k_building_arena, // the game shows it as Arena of Honor
	k_town_building_count
};

#endif
