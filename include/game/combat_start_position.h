// Where the stacks of an army stand when a combat begins.
#ifndef COMBAT_START_POSITION_H
#define COMBAT_START_POSITION_H

#include "map_point_2d.h"

// For each t_formation_type, for the attacker and for the defender, and for each place in the army:
// the cell in the middle of the creature. Nothing reads the places of the attacker for a fort or a
// castle, because that army keeps its own formation.
extern t_map_point_2d const k_combat_start_position[][2][7];

#endif
