// How large a map is.
#ifndef MAP_SIZE_H
#define MAP_SIZE_H

#include "fixed_ints.h"

enum t_map_size : i32
{
	k_map_size_small,
	k_map_size_medium,
	k_map_size_large,
	k_map_size_extra_large,
	k_map_size_count
};

i32 const k_small_map_size = 76; // the most tiles on a side, for each size
i32 const k_medium_map_size = 152;
i32 const k_large_map_size = 228;

#endif
