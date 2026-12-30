// What the game knows about each building of each kind of town.
#ifndef BUILDING_TRAITS_H
#define BUILDING_TRAITS_H

#include <string>
#include <vector>

#include "creature_type.h"
#include "material_array.h"
#include "town_building.h"
#include "town_image_level.h"
#include "town_type.h"
#include "two_way_facing.h"

int const k_library_count = 2; // of a town, one for each of the two neighboring alignments

// Evidence: the constructor (0x0059f740) and read_traits (0x0059fbe0) have the
// members, the names are ours.
struct t_building_traits
{
	char const*      layer_name; // the keyword of the building, NULL if the town does not have it
	std::string      name;
	t_material_array cost;
	std::string      help_text;
	t_creature_type  creature; // that lives in it, or k_creature_none
}; // SIZE(t_building_traits, 0x44)

std::vector<t_creature_type> const& get_portal_creature_types(); // the creatures that a creature portal can bring
char const*                         get_town_image_keyword(t_town_image_level level);

// The model of a town on the adventure map.
char const* get_town_model_name(t_town_type town, t_town_image_level level, t_two_way_facing facing);

t_building_traits const& get_traits(t_town_type town, t_town_building building);

#endif
