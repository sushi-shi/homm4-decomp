// How two alignments get on with each other: the five that have magic stand in a
// circle, might stands apart.
#ifndef ALIGNMENT_RELATIONSHIP_H
#define ALIGNMENT_RELATIONSHIP_H

#include "fixed_ints.h"
#include "town_type.h"

enum t_alignment_relationship : i32
{
	k_alignment_same,
	k_alignment_adjacent, // neighbors in the circle
	k_alignment_might,    // one of the two is might
	k_alignment_opposed
};

t_alignment_relationship get_alignment_relationship(t_town_type left, t_town_type right);

#endif
