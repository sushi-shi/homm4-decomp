// The buildings of a town whose kind the game chooses: their names, and how they depend on each
// other. Only the buildings that every kind of town has are there.
//
// Evidence: the names of the file and of the functions are ours; in the alphabet of the linked
// objects it stands between random_monster_experience and resource_dir.
#ifndef RANDOM_TOWN_BUILDING_TRAITS_H
#define RANDOM_TOWN_BUILDING_TRAITS_H

#include <string>

#include "town_building.h"

std::string const& get_random_town_building_name(t_town_building building);
// The building that a town must have before, or k_building_none.
t_town_building    get_random_town_base_building(t_town_building building);
// The building that a town cannot have together with this one, or k_building_none.
t_town_building    get_random_town_alternative_building(t_town_building building);
bool               random_town_has_building(t_town_building building);

#endif
