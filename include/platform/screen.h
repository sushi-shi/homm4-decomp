// The screen that the player sees: pixels of 16 bits, five of red, six of green and five of blue.
//
//     the game's windows --paint--> the game's back buffer --copy_to_screen--> the screen --> the system's window
//
// The game draws in its own memory and copies what changed. What is copied the player sees: when the game next
// waits, or after a few milliseconds if it computes on. The system shows the screen as large as its window is,
// keeping the shape; the game does not hear of that.
#ifndef PLATFORM_SCREEN_H
#define PLATFORM_SCREEN_H

#include <stdint.h>

#include "fixed_ints.h"

namespace platform
{
	uint16_t const k_red_mask = 0xf800;
	uint16_t const k_green_mask = 0x07e0;
	uint16_t const k_blue_mask = 0x001f;

	// The game's three sizes are 800x600, 1024x768 and 1280x1024. Called again, it changes the size or the kind;
	// the screen is black afterwards. full_screen: without a frame, over the whole monitor.
	void open_screen(i32 width, i32 height, bool full_screen);

	// Copies a rectangle that lies inside the screen. The rows of the source are pitch bytes apart.
	void copy_to_screen(i32 x, i32 y, i32 width, i32 height, uint16_t const* pixels, i32 pitch);
}

#endif
