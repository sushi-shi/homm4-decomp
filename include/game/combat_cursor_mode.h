// What a click on the battlefield does, by the choice of the player.
//
// The game tries the action of the mode first, and others if that one is not possible at the place.
// After an attack in the melee mode a creature stays, also one that could strike and return.
//
// Evidence: the type has a known name, those of the values are ours, after the five buttons of
// t_combat_window. get_combat_user_action (0x00626fb0) and t_combat_user_action_melee (0x006261b0)
// ask for them.
#ifndef COMBAT_CURSOR_MODE_H
#define COMBAT_CURSOR_MODE_H

enum t_combat_cursor_mode
{
	k_combat_cursor_mode_none = -1,
	k_combat_cursor_mode_ranged,
	k_combat_cursor_mode_strike_and_return,
	k_combat_cursor_mode_melee,
	k_combat_cursor_mode_spell,
	k_combat_cursor_mode_move,

	k_combat_cursor_mode_count
};

#endif
