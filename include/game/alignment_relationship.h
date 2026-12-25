// How two alignments get on with each other: the five that have magic stand in a
// circle, might stands apart.
#ifndef ALIGNMENT_RELATIONSHIP_H
#define ALIGNMENT_RELATIONSHIP_H

#include "town_type.h"

// Evidence: the names of the constants are ours, after what the function returns for them.
enum t_alignment_relationship
{
	k_alignment_same,
	k_alignment_adjacent, // neighbours in the circle
	k_alignment_might,    // one of the two is might
	k_alignment_opposed
};

t_alignment_relationship get_alignment_relationship(t_town_type left, t_town_type right);

#endif
