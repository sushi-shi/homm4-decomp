// Where the stacks of an army stand when a combat begins.
//
// Evidence: the debug map has the name and the type. add_creatures (0x00846640) and place_army
// (0x0062df10) read the table.
#ifndef COMBAT_START_POSITION_H
#define COMBAT_START_POSITION_H

#include "map_point_2d.h"

// For each t_formation_type, for the attacker and for the defender, and for each place in the army:
// the cell in the middle of the creature. Nothing reads the places of the attacker for a fort or a
// castle, because that army keeps its own formation.
extern t_map_point_2d const k_combat_start_position[][2][7];

#endif
