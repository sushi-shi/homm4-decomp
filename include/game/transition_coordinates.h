// The codes of the transitions between two terrains.
//
// A transition is written as a decimal number of four digits with values from 0 to 3. The numbers
// 4, 40, 400 and 4000 stand for special transitions. The translated code of the first kind is 0 to
// 255, and the four of the second kind follow, 4000 first.
#ifndef TRANSITION_COORDINATES_H
#define TRANSITION_COORDINATES_H

#include "fixed_ints.h"

i32 const k_transition_code_count = 260;

// The masks in the pictures of a set: the column and the row of the upper left corner, and the
// code. The last one has -1.
extern i32 const k_transition_coordinates[][3];

i32  translate_transition_code(i32 code);
bool is_land_transition_code(i32 code);
bool is_ocean_transition_code(i32 code);
bool is_river_transition_code(i32 code);

#endif
