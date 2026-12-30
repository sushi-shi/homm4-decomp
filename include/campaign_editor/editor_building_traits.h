// How the buildings of a town depend on each other in the editor, for a town whose kind is known.
#ifndef EDITOR_BUILDING_TRAITS_H
#define EDITOR_BUILDING_TRAITS_H

#include "building_traits.h"
#include "town_building.h"
#include "town_type.h"

// The building that a town must have before, or k_building_none.
t_town_building get_base_building(t_town_type town, t_town_building building);
// The building that a town cannot have together with this one, or k_building_none.
t_town_building get_alternative_building(t_town_type town, t_town_building building);
inline bool town_has_building(t_town_type town, t_town_building building)
{
	return get_traits(town, building).layer_name != NULL;
}

#endif
