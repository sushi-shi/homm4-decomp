// How large a map is.
//
// Evidence: the names are ours; the table of the points for a won battle has a row
// for each of the four sizes.
#ifndef MAP_SIZE_H
#define MAP_SIZE_H

enum t_map_size
{
	k_map_size_small,
	k_map_size_medium,
	k_map_size_large,
	k_map_size_extra_large,
	k_map_size_count
};

int const k_small_map_size = 76; // the most tiles on a side, for each size
int const k_medium_map_size = 152;
int const k_large_map_size = 228;

#endif
