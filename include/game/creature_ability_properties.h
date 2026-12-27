// What the game shows about each ability of creatures.
#ifndef CREATURE_ABILITY_PROPERTIES_H
#define CREATURE_ABILITY_PROPERTIES_H

#include <string>

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "creature_ability.h"

class t_bitmap_group;

std::string                  get_ability_keyword(t_creature_ability ability);
std::string                  get_ability_name(t_creature_ability ability);
std::string                  get_ability_help(t_creature_ability ability);
t_cached_ptr<t_bitmap_group> get_ability_icons(i32 size); // one image for each ability; there is only one size

#endif
