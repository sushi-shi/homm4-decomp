// HOMM4_INPUT_REPLAY: a script of timed input for runs without a person. Reading it is separate from SDL.
//
//     # comment                     blank lines and comments are skipped
//     0 move 320 240                 times are milliseconds of the game's clock from the start; "+n" is n after
//     +40 left-down 320 240          the line before
//     +40 left-up 320 240
//     +500 click 100 200             left-down then left-up
//     +100 right-down 50 60          right-up likewise
//     +100 key-down Return           SDL's names of the keys; quote names with spaces
//     +10 key-up Return
//     +100 key-down A U+0061         and the character it typed in the player's layout
//     +100 key Escape                key-down then key-up
//     +100 type "Dragon 2"           the characters alone, as typed text
//     +1000 shot main-menu           HOMM4_SCREENSHOT + name + ".bmp"
//     +10 close                      the player closes the window
//     +10 exit 0                     ends the program with that status
//     +10 focus-lost                 another program comes to the front
//     +10 focus-gained               and the game again
//     +0 advance 25                  the clock moves on by itself: the time a recorded game spent computing
//     0 date 1766400000              the time of day when the clock starts, in seconds since 1970
//
// Positions are pixels of the game's screen. Times may not go back; lines with the same time keep their order. A
// recording (HOMM4_INPUT_RECORD) writes the same format with absolute times.
#ifndef PLATFORM_HOSTED_INPUT_REPLAY_H
#define PLATFORM_HOSTED_INPUT_REPLAY_H

#include <cstdint>
#include <string>
#include <vector>

#include "fixed_ints.h"

namespace platform
{
	struct t_replay_action
	{
		enum class t_kind
		{
			move,
			left_down,
			left_up,
			right_down,
			right_up,
			key_down,
			key_up,
			type,
			shot,
			close,
			exit,
			focus_lost,
			focus_gained,
			date,
			advance
		};

		std::uint32_t time = 0;
		t_kind        kind = t_kind::move;
		i32           x = 0;
		i32           y = 0;
		// The name of the key or of the screenshot, or the typed text.
		std::string name;
		// The character a key-down types, in Unicode; 0 for none.
		std::uint32_t typed = 0;
		i32           status = 0;
		// The seconds of a date or the milliseconds of an advance.
		std::int64_t amount = 0;
		i32          line = 0;
	};

	// Reads a script. On failure returns false and describes the first bad line in error.
	bool parse_replay(std::string const& text, std::vector<t_replay_action>& actions, std::string& error);

	// One line of a script for the action, with its absolute time and no newline; parse_replay reads it back as the
	// same action.
	std::string format_action(t_replay_action const& action);
}

#endif
