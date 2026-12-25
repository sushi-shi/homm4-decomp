// What a click on the battlefield does, by the choice of the player.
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
