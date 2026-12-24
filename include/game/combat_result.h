// How a combat ended.
//
// Evidence: attacker_lost, attacker_won, defender_lost and defender_won are in the debug map; no name of a value is left. The numbers are
// those that t_army::on_combat_end (0x00522E20) tests.
#ifndef COMBAT_RESULT_H
#define COMBAT_RESULT_H

enum t_combat_result
{
	k_combat_result_0, // up to 3 the defender has won
	k_combat_result_1,
	k_combat_result_2,
	k_combat_result_3,
	k_combat_result_4, // up to 7 the attacker has won
	k_combat_result_5,
	k_combat_result_6,
	k_combat_result_7,
	k_combat_result_both_lost
};

inline bool attacker_lost(t_combat_result result)
{
	return result <= k_combat_result_3 || result == k_combat_result_both_lost;
}

inline bool attacker_won(t_combat_result result)
{
	return result >= k_combat_result_4 && result <= k_combat_result_7;
}

inline bool defender_lost(t_combat_result result)
{
	return result >= k_combat_result_4;
}

inline bool defender_won(t_combat_result result)
{
	return result >= k_combat_result_0 && result <= k_combat_result_3;
}

#endif
