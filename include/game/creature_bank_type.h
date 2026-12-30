// The kinds of creature banks: places on the adventure map where creatures guard a treasure.
//
// Evidence: the values and the names of the constants follow the table of keywords
// in creature_bank_type.cpp.
#ifndef CREATURE_BANK_TYPE_H
#define CREATURE_BANK_TYPE_H

#include <string>

enum t_creature_bank_type
{
	k_bank_none = -1, // no such keyword; the name is ours
	k_bank_pirate_islands,
	k_bank_dragon_city,
	k_bank_keep,
	k_bank_griffin_nest,
	k_bank_graveyard,
	k_bank_pyramid,
	k_bank_ivory_tower,
	k_bank_dwarven_mines,
	k_bank_minotaurs_maze,
	k_bank_temple_of_light,
	k_bank_faerie_ring,
	k_bank_bandit_camp,
	k_bank_imp_cache,
	k_bank_magic_lamp,
	k_bank_shipwreck,
	k_bank_ruins,
	k_bank_forest_glenn,
	k_bank_lair,
	k_bank_derelict_ship,
	k_bank_crypt,
	k_bank_harpy_nest,
	k_bank_type_count
};

// k_bank_none if there is no such keyword. Case does not matter.
t_creature_bank_type get_creature_bank_type(std::string const& keyword);
std::string          get_keyword(t_creature_bank_type type);

#endif
