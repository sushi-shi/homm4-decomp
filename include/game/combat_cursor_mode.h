// What a click on the battlefield does, by the choice of the player.
//
// The game tries the action of the mode first, and others if that one is not possible at the place.
// After an attack in the melee mode a creature stays, also one that could strike and return.
#ifndef COMBAT_CURSOR_MODE_H
#define COMBAT_CURSOR_MODE_H

#include "fixed_ints.h"

enum t_combat_cursor_mode : i32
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
