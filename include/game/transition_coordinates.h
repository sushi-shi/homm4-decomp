// The codes of the transitions between two terrains.
//
// A transition is written as a decimal number of four digits with values from 0 to 3. The numbers
// 4, 40, 400 and 4000 stand for special transitions. The translated code of the first kind is 0 to
// 255, and the four of the second kind follow, 4000 first.
//
// Each digit belongs to one corner of the tile. Going clockwise, a 1 says that the terrain comes
// from the tile before the corner, a 2 from the tile after it, and a 3 from both. A 4 says that
// only the tile across the corner has it.
//
//                  north  ...d
//                      /\
//                     /  \
//                    /    \
//      west  ..c.   <      >   east  a...
//                    \    /
//                     \  /
//                      \/
//                  south  .b..
//
//      bits of the translated code    7 6   5 4   3 2   1 0
//      digit                           d     c     b     a
//
//      4000 is 256   400 is 257   40 is 258   4 is 259
//
// For example, 21 comes in over the whole northwest side: 2 at the west corner, 1 at the north one.
#ifndef TRANSITION_COORDINATES_H
#define TRANSITION_COORDINATES_H

#include "fixed_ints.h"

i32 const k_transition_code_count = 260;

// The columns of k_transition_coordinates.
enum t_transition_coordinate_column : i32
{
	k_transition_column_left,
	k_transition_column_top,
	k_transition_column_code
};

// The masks in the pictures of a set: the column and the row of the upper left corner, and the
// code. The last one has -1.
extern i32 const k_transition_coordinates[][3];

i32  translate_transition_code(i32 code);
bool is_land_transition_code(i32 code);
bool is_ocean_transition_code(i32 code);
bool is_river_transition_code(i32 code);

#endif
