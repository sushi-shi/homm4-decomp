// The sizes of the screen among which the player can choose. The game asks Windows at its
// start which ones there are.
#ifndef SCREEN_RESOLUTION_H
#define SCREEN_RESOLUTION_H

#include "fixed_ints.h"

struct t_graphics_mode
{
	u16 width;
	u16 height;
	bool           is_available;
};

// The three resolutions, in the order of g_game_graphics_modes.
enum t_resolution : i32
{
	k_low_resolution,
	k_medium_resolution,
	k_high_resolution,

	k_game_graphics_mode_count
};

// The width alone stands for the resolution where the player's choice is kept and where the game
// takes the pictures for it.
i32 const k_low_resolution_width = 800;
i32 const k_low_resolution_height = 600;
i32 const k_medium_resolution_width = 1024;
i32 const k_medium_resolution_height = 768;
i32 const k_high_resolution_width = 1280;
i32 const k_high_resolution_height = 1024;

extern t_graphics_mode g_game_graphics_modes[k_game_graphics_mode_count];

#endif
