#include "stdafx.h"

#include "map_sizes.h"

static int const k_sizes[k_map_size_count] = { 76, 152, 228, 304 };

VA(0x005e4220, 0x8)
int get_map_size(t_map_size type)
{
	return k_sizes[type];
}
