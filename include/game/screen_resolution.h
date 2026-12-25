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

int const k_game_graphics_mode_count = 3;

extern t_graphics_mode g_game_graphics_modes[k_game_graphics_mode_count]; // 800 x 600, 1024 x 768, 1280 x 1024

#endif
