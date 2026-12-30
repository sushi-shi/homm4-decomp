#include "stdafx.h"

#include "map_sizes.h"

// The game uses the first three lengths as upper bounds for the size classes.
static int const k_extra_large_map_size = 304;
static int const k_sizes[k_map_size_count] = {
	k_small_map_size, k_medium_map_size, k_large_map_size, k_extra_large_map_size
};

VA(0x005e4220, 0x8)
int get_map_size(t_map_size type)
{
	return k_sizes[type];
}
