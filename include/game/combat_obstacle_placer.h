// Chooses the obstacles of a battlefield.
//
// Evidence: partial. read_weights (0x00608DB0) shows the three groups of numbers, the names of the types and the functions
// are those of the debug build.
#ifndef COMBAT_OBSTACLE_PLACER_H
#define COMBAT_OBSTACLE_PLACER_H

#include <vector>

#include "combat_header_table.h"
#include "obstacle_type.h"
#include "terrain_type.h"

int const k_basic_terrain_count = k_terrain_subterranean + 1;

// How well a kind of obstacle suits its surroundings, from the table combat_obstacles.
struct t_obstacle_weighting
{
	int terrain[k_basic_terrain_count];
	int adjacent[k_obstacle_type_count];
	int overlap[k_obstacle_type_count];
};

struct t_obstacle_weight
{
	t_combat_header_obstacle_data const* data;
	int                                  weight;
};

std::vector<t_combat_header_obstacle_data> const& get_obstacle_data();
t_obstacle_weighting const&                       get_weighting(t_obstacle_type type);

#endif
