// The sizes of the screen among which the player can choose. The game asks Windows at its start which ones there are.
#ifndef SCREEN_RESOLUTION_H
#define SCREEN_RESOLUTION_H

struct t_screen_resolution
{
	unsigned short width;
	unsigned short height;
	bool           is_available;
};

extern t_screen_resolution g_screen_resolutions[3]; // 800 x 600, 1024 x 768, 1280 x 1024

#endif
