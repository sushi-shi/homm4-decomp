// The two sides of a combat.
//
// Evidence: the debug map has the type and other_side (compiled into report_combat_results). The
// names of the constants are ours.
#ifndef COMBAT_SIDE_H
#define COMBAT_SIDE_H

enum t_combat_side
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
