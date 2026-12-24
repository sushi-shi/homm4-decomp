#include "precompiled.h"

#include "alignment_relationship.h"

#include "va.h"

//      life
//  nature  order
//   chaos death
VA(0x0051ecf0, 0x42)
t_alignment_relationship get_alignment_relationship(t_town_type left, t_town_type right)
{
	if (left == right)
		return k_alignment_same;
	if (left == k_town_might || right == k_town_might)
		return k_alignment_might;

	int distance = (left - right + k_town_might) % k_town_might;

	if (distance == 1 || distance == k_town_might - 1)
		return k_alignment_adjacent;
	return k_alignment_opposed;
}
