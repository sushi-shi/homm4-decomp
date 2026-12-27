// How the buildings of a town stand in its picture.
#ifndef TOWN_DRAWING_H
#define TOWN_DRAWING_H

#include "fixed_ints.h"
#include "town_building.h"
#include "town_type.h"

#include <bitset>

struct t_town_drawing_order
{
	t_town_building const* buildings; // from the back to the front
	i32                    count;
};

t_town_drawing_order const&               get_drawing_order(t_town_type type);
std::bitset<k_town_building_count> const& get_replaced_buildings(t_town_building building); // that vanish behind it

#endif
