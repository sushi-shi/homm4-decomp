// What Linux and the browser each do in a way of their own. The folders linux and web define all of this, and the
// build takes one of them (docs/porting.md); no other file asks what it is compiled for.
//
//     the rest of the platform library
//                system.h
//           +-------+-------+
//         linux            web
#ifndef PLATFORM_HOSTED_SYSTEM_H
#define PLATFORM_HOSTED_SYSTEM_H

#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>

#include <chrono>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "fixed_ints.h"

namespace platform::system
{
	// --- Time --------------------------------------------------------------------------------------------------

	// Stands still until the moment, or not at all if it is past. A page goes on meanwhile.
	void sleep_until(std::chrono::steady_clock::time_point moment);

	// Stands still until the system has something for the window (the mouse, a key, the window itself) or the
	// moment has come.
	void rest_until(std::chrono::steady_clock::time_point moment);

	// The game waits, looks for an event or reads the clock. A browser then gets a turn when one is due.
	void give_turn();

	// --- Flows of control --------------------------------------------------------------------------------------

	// A flow of control with a stack of its own: a thread on Linux, a fiber in a browser. One of them runs at a
	// time, until it switches to another; the game's tasks (host.h) are built on them.
	//
	//     main  ---switch_to(a)          goes on---...
	//                         \          /
	//     a                    ---------switch_to(main)
	class t_flow
	{
	public:
		// The flow the program started with, which makes this.
		t_flow();
		// Runs body from the first switch to it. When body returns, the flow is over and back goes on; only then
		// may the flow be destroyed.
		t_flow(std::function<void()> body, t_flow& back);
		~t_flow();
		t_flow(t_flow const&) = delete;
		t_flow& operator=(t_flow const&) = delete;

		// This flow, which is the running one, rests until another switches back.
		void switch_to(t_flow& next);

	private:
		struct t_state;

		std::unique_ptr<t_state> m_state;
	};

	// --- Files -------------------------------------------------------------------------------------------------

	// The player's folder when HOMM4_USER_DATA names none.
	std::string player_folder();

	// The folder of the installed game when HOMM4_DATA names none, if the system knows one.
	std::optional<std::string> installed_game();

	// --- The window --------------------------------------------------------------------------------------------

	// How the game's window differs. A page may only fill the screen on the player's own gesture.
	struct t_window_kind
	{
		SDL_WindowFlags flags;
		SDL_ScaleMode   scaling;
		bool            game_may_fill_screen;
	};

	extern t_window_kind const k_window;

	// Before SDL starts.
	void set_sdl_hints();

	// --- Evidence ----------------------------------------------------------------------------------------------

	// Writes the last screen and a backtrace to these files when the program crashes or a signal ends it.
	void install_crash_handler(std::string const& report_path, std::string const& screen_path);

	// The bytes that the program has taken from the system.
	u32 allocated_memory();
}

#endif
