// The rings around the creatures of an army, and the pictures of an empty place.
#ifndef CREATURE_RINGS_H
#define CREATURE_RINGS_H

#include "bitmap_group_cache.h"

// Which of the nine pictures of a ring stands around a place: three rows of three, from the top left.
struct t_ring_place
{
	int row;
	int column;
};

extern t_bitmap_group_cache g_creature_rings;

#endif
