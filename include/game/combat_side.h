// The two sides of a combat.
#ifndef COMBAT_SIDE_H
#define COMBAT_SIDE_H

#include "fixed_ints.h"

enum t_combat_side : i32
{
	k_combat_side_attacker,
	k_combat_side_defender,

	k_combat_side_count
};

inline t_combat_side other_side(t_combat_side side)
{
	if (side == k_combat_side_attacker)
		return k_combat_side_defender;
	return k_combat_side_attacker;
}

#endif
