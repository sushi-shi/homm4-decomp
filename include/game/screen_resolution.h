// The sizes of the screen among which the player can choose. The game asks Windows at its
// start which ones there are.
#ifndef SCREEN_RESOLUTION_H
#define SCREEN_RESOLUTION_H

struct t_graphics_mode
{
	unsigned short width;
	unsigned short height;
	bool           is_available;
};

// The three resolutions, in the order of g_game_graphics_modes.
//
// Evidence: the names of the values and of the sizes below are ours.
enum t_resolution
{
	k_low_resolution,
	k_medium_resolution,
	k_high_resolution,

	k_game_graphics_mode_count
};

// The width alone stands for the resolution where the player's choice is kept and where the game
// takes the pictures for it.
int const k_low_resolution_width = 800;
int const k_low_resolution_height = 600;
int const k_medium_resolution_width = 1024;
int const k_medium_resolution_height = 768;
int const k_high_resolution_width = 1280;
int const k_high_resolution_height = 1024;

extern t_graphics_mode g_game_graphics_modes[k_game_graphics_mode_count];

#endif
