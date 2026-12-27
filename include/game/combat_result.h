// How a combat ended.
#ifndef COMBAT_RESULT_H
#define COMBAT_RESULT_H

#include "fixed_ints.h"

enum t_combat_result : i32
{
	k_combat_result_none = -1, // it has not ended yet
	k_combat_result_attacker_defeated, // up to 3 the defender has won
	k_combat_result_attacker_retreated,
	k_combat_result_attacker_surrendered,
	k_combat_result_attacker_used_town_gate,
	k_combat_result_defender_defeated, // up to 7 the attacker has won
	k_combat_result_defender_retreated,
	k_combat_result_defender_surrendered,
	k_combat_result_defender_used_town_gate,
	k_combat_result_both_lost
};

inline bool attacker_lost(t_combat_result result)
{
	return result <= k_combat_result_attacker_used_town_gate || result == k_combat_result_both_lost;
}

inline bool attacker_won(t_combat_result result)
{
	return result >= k_combat_result_defender_defeated && result <= k_combat_result_defender_used_town_gate;
}

inline bool defender_lost(t_combat_result result)
{
	return result >= k_combat_result_defender_defeated;
}

inline bool defender_won(t_combat_result result)
{
	return result >= k_combat_result_attacker_defeated && result <= k_combat_result_attacker_used_town_gate;
}

#endif
