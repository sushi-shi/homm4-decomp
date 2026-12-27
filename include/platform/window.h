// The game's one window: what the player does with the mouse, the keys and the window itself, as events that
// windows_game.cpp hands to the game's windows.
//
//     process_message          next_event            one event, false if there is none
//                              wait_for_event        rests until one comes or the time is over
//
// The window's inside is the screen (screen.h), and every position is a pixel of that screen: the system may show
// the window larger or smaller. Under a replay the events come from the script and the host's mouse and keys are
// ignored; the position of the mouse and the keys that are down follow the events in both cases.
#ifndef PLATFORM_WINDOW_H
#define PLATFORM_WINDOW_H

#include <stdint.h>

#include "fixed_ints.h"

namespace platform
{
	enum t_event_kind
	{
		k_event_mouse_move,
		k_event_left_button_down,
		k_event_left_button_up,
		k_event_left_double_click,   // in place of the second button down, as Windows sends it
		k_event_right_button_down,
		k_event_right_button_up,
		k_event_right_double_click,
		k_event_key_down,            // key: one of keys.h. A key that is held comes again and again.
		k_event_key_up,
		k_event_character,           // key: the character that was typed, in the game's code page
		k_event_activate,            // the window came to the front
		k_event_deactivate,          // another program did
		k_event_close                // the player closed the window
	};

	struct t_event
	{
		t_event_kind kind;
		i32          key;
		// For the events of the mouse: where it is, and what is held down.
		i32  x;
		i32  y;
		bool left_button;
		bool right_button;
		bool middle_button;
		bool control_key;
		bool shift_key;
	};

	// False if the system gives no window.
	bool open_window(char const* title);
	void close_window();

	bool next_event(t_event& event);
	// Rests until there is an event, but no longer than this. The game's other tasks run meanwhile, the screen is
	// shown, and under a replay the clock moves on.
	void wait_for_event(uint32_t milliseconds);

	void get_mouse_position(i32& x, i32& y);
	// A key of keys.h.
	bool is_key_down(i32 key);
}

// The game's entry, in windows_game.cpp. The platform's main calls it when the system is ready, with the arguments
// of the command line in one text, as WinMain got them.
i32 game_main(char const* command_line);

#endif
