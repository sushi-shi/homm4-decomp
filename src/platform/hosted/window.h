// The game's window on the host: one screen of 16-bit pixels shown through SDL3, and the player's input as the
// events of platform/window.h, with the replay, the recording and the screenshots.
#ifndef PLATFORM_HOSTED_WINDOW_H
#define PLATFORM_HOSTED_WINDOW_H

#include <cstdint>
#include <optional>
#include <string>

namespace platform::window
{
	// Starts SDL's video. A replay (HOMM4_INPUT_REPLAY) drives the game alone: the host's own mouse and keys are
	// ignored, and a script that cannot be read stops the program. A record path names the file that keeps the
	// input.
	bool startup(std::string const& record_path, std::string const& screenshot_prefix);

	// The date that the replay's script gives, if there is a replay and it has one.
	std::optional<std::int64_t> replay_date();
	// The end of the recording, among the last things of the program.
	void shutdown();

	// Takes the window down, when the game says that the program ends (system.h, the end of the program). Nothing is
	// shown after it: the game's global objects, which go later, may still wait for a task.
	void take_down();

	// Whether next_event has one. Takes in what the host and the replay have up to the clock's time, and the
	// screenshots that the replay asks for.
	bool has_event();

	// The time of the clock at which the replay acts next, if one runs and has something left.
	std::optional<std::uint32_t> next_action_time();

	// Shows what was copied to the screen, on the main task.
	void present();
	// The game also draws and then computes, loads or sleeps without looking for an event, and the player saw each
	// copy at once. So where the game reads the clock, copies again or opens a file, a copy that has stood for some
	// milliseconds is shown first: longer than the pieces of one picture take, so that no half-drawn one is shown.
	void present_standing();

	// The screen as a 24-bit BMP, with calls that are safe in a signal handler.
	void save_screen_in_handler(char const* path);
}

#endif
