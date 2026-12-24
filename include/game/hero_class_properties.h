// The classes of heroes, and what they look like in combat.
//
// Evidence: only what the units matched so far use is described.
#ifndef HERO_CLASS_PROPERTIES_H
#define HERO_CLASS_PROPERTIES_H

#include <string>

#include "town_type.h"

// The names of the constants are ours, after the keywords "fighter", "archer" and "mage".
enum t_hero_combat_model_type
{
	k_hero_model_fighter,
	k_hero_model_archer,
	k_hero_model_mage,
	k_hero_model_count
};

// For example "hero.life_archer_female".
std::string get_combat_type_keyword(t_town_type alignment, t_hero_combat_model_type type, bool is_male);

#endif
