// Where the stacks of an army stand when a combat begins.
//
// Evidence: the debug map has the name and the type. add_creatures (0x00846640) and place_army
// (0x0062df10) read the table.
#ifndef COMBAT_START_POSITION_H
#define COMBAT_START_POSITION_H

#include "combat_side.h"
#include "map_point_2d.h"

// For each t_formation_type, for the attacker and for the defender, and for each place in the army:
// the cell in the middle of the creature. Nothing reads the places of the attacker for a fort or a
// castle, because that army keeps its own formation.
//
// On the screen the attacker stands at the lower left and the defender at the upper right. Here
// the battlefield is turned: its rows run across and their numbers grow downward, the columns grow
// to the right. The digits are the places in the army.
//
//                    loose           tight         square        bridge
//
//     defender                                       6
//                   1   3   5       1  3  5       1  3  5       5  3  1
//                 0   2   4   6    0  2  4  6     0  2  4       6  4  2  0
//
//     attacker    0   2   4   6    0  2  4  6     0  2  4       0  2  4  6
//                   1   3   5       1  3  5       1  3  5          1  3  5
//                                                    6
//
// The places of a rank are 9 cells apart in the loose formation and 7 in the others, and so are
// the ranks. In a siege the defender has these places, with the enemy below them:
//
//             column  23      31       40       49      57        67     74
//     fort    row 43  0       1        2        3       4         5      6
//     castle  row 25                             3
//             row 36                 1                      5
//             row 43  0                2                4                6
extern t_map_point_2d const k_combat_start_position[][k_combat_side_count][7];

#endif
