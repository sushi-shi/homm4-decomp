// How a combat ended.
//
// Evidence: attacker_lost, attacker_won, defender_lost and defender_won are in the debug map. The
// numbers are those that t_army::on_combat_end (0x00522e20) tests, and the values are named after the
// texts that t_combat_results_dialog::create_text shows for them.
#ifndef COMBAT_RESULT_H
#define COMBAT_RESULT_H

enum t_combat_result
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
