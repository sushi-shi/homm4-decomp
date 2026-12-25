// The rings around the creatures of an army, and the pictures of an empty place.
#ifndef CREATURE_RINGS_H
#define CREATURE_RINGS_H

#include "bitmap_group_cache.h"

// The nine pictures of a ring.
int const k_ring_rows = 3;
int const k_ring_columns = 3;

// Which of them stands around a place, from the top left.
struct t_ring_place
{
	int row;
	int column;
};

extern t_bitmap_group_cache g_creature_rings;

#endif
