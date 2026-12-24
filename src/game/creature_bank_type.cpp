#include "precompiled.h"

#include "creature_bank_type.h"

#include "enum_map.h"
#include "va.h"

namespace
{
	DATA(0x00a646b8)
	t_char_ptr_pair const k_bank_keywords[] = {
		{ k_bank_pirate_islands, "pirate_islands" },
		{ k_bank_dragon_city, "dragon_city" },
		{ k_bank_keep, "keep" },
		{ k_bank_griffin_nest, "griffin_nest" },
		{ k_bank_graveyard, "graveyard" },
		{ k_bank_pyramid, "pyramid" },
		{ k_bank_ivory_tower, "ivory_tower" },
		{ k_bank_dwarven_mines, "dwarven_mines" },
		{ k_bank_minotaurs_maze, "minotaurs_maze" },
		{ k_bank_temple_of_light, "temple_of_light" },
		{ k_bank_faerie_ring, "faerie_ring" },
		{ k_bank_bandit_camp, "bandit_camp" },
		{ k_bank_imp_cache, "imp_cache" },
		{ k_bank_magic_lamp, "magic_lamp" },
		{ k_bank_shipwreck, "shipwreck" },
		{ k_bank_ruins, "ruins" },
		{ k_bank_forest_glenn, "forest_glenn" },
		{ k_bank_lair, "lair" },
		{ k_bank_derelict_ship, "derelict_ship" },
		{ k_bank_crypt, "crypt" },
		{ k_bank_harpy_nest, "harpy_nest" },
	};
	int const k_bank_keyword_count = sizeof(k_bank_keywords) / sizeof(k_bank_keywords[0]);

	DATA(0x00ab0bb0)
	t_enum_map<t_creature_bank_type> const k_bank_map(
		k_bank_keywords, k_bank_keywords + k_bank_keyword_count, k_bank_type_count, t_creature_bank_type(-1));
}

VA(0x0064bf40, 0x13a)
t_creature_bank_type get_creature_bank_type(std::string const& keyword)
{
	return k_bank_map[keyword];
}

// Dead in retail (never called):
std::string get_keyword(t_creature_bank_type type)
{
	return k_bank_map[type];
}
