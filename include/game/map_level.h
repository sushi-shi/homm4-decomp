// The levels of an adventure map. A map has the surface alone or both.
#ifndef MAP_LEVEL_H
#define MAP_LEVEL_H

#include "fixed_ints.h"

enum t_map_level : i32
{
	k_map_level_surface,
	k_map_level_underground
};

#endif
