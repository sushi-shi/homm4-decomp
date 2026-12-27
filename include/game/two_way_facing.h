// The two directions that a building of the adventure map can look into.
#ifndef TWO_WAY_FACING_H
#define TWO_WAY_FACING_H

#include "fixed_ints.h"

enum t_two_way_facing : i32
{
	k_facing_left,
	k_facing_right,
	k_two_way_facing_count
};

#endif
