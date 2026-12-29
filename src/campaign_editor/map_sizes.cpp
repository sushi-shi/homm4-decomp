#include "precompiled.h"

#include "map_sizes.h"

static i32 const k_sizes[k_map_size_count] = { 76, 152, 228, 304 };

i32 get_map_size(t_map_size type)
{
	return k_sizes[type];
}
