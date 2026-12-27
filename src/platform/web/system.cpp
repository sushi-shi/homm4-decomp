// The browser. The page mounts the two folders and starts the program.
#include "../hosted/system.h"

#include <SDL3/SDL_hints.h>

#include <emscripten.h>
#include <emscripten/heap.h>

#include <cmath>

namespace platform::system
{
namespace
{
	// A turn of the browser is due when this long has passed since the last one.
	double const k_turn_milliseconds = 10.0;
	double       g_last_turn = 0;

	// The browser handles its events, draws the page and feeds the sound device only between calls into the
	// program, and the game never returns from its loops. So the program gives the browser a turn (Asyncify sets
	// the call stack aside and takes it up again) at the moments the game waits, looks for an event or reads the
	// clock. A turn changes nothing the game can see.
	//
	// A message to the page's own port comes back as the next task of the browser's loop, without the least wait
	// that nested timers get.
	EM_ASYNC_JS(void, homm4_browser_turn, (), {
		await new Promise(resolve => {
			const channel = new MessageChannel();
			channel.port1.onmessage = () => resolve();
			channel.port2.postMessage(null);
		});
	});

	void turn()
	{
		homm4_browser_turn();
		g_last_turn = emscripten_get_now();
	}
}

// The page sizes the canvas; SDL makes it that many pixels of the device. The page scales the screen by any factor,
// and pixel art keeps the pixels sharp and of equal size, blending only the edges between them.
t_window_kind const k_window = {
	SDL_WINDOW_HIGH_PIXEL_DENSITY,
	SDL_SCALEMODE_PIXELART,
	false,
};

void give_turn()
{
	if (emscripten_get_now() - g_last_turn >= k_turn_milliseconds)
		turn();
}

// The browser's timers count whole milliseconds and wait one or more, up to 4 when they are nested.
void sleep_until(std::chrono::steady_clock::time_point moment)
{
	std::chrono::duration<double, std::milli> const left = moment - std::chrono::steady_clock::now();

	if (left.count() <= 0)
	{
		turn();
		return;
	}
	emscripten_sleep(static_cast<unsigned>(std::ceil(left.count())));
	g_last_turn = emscripten_get_now();
}

// The browser's events arrive during any turn, so the rest is taken in short steps, and the caller looks after each.
void rest_until(std::chrono::steady_clock::time_point moment)
{
	sleep_until(std::min(moment, std::chrono::steady_clock::now() + std::chrono::milliseconds(4)));
}

std::string player_folder()
{
	return "/user";
}

// The page asks for the game before it starts the program.
std::optional<std::string> installed_game()
{
	return "/game";
}

void set_sdl_hints()
{
	// SDL would give the browser a turn at every picture it shows and every delay, each a timer of at least a
	// millisecond; give_turn and sleep_until give them.
	SDL_SetHint(SDL_HINT_EMSCRIPTEN_ASYNCIFY, "0");
}

// A page gets no signals, and the browser's console shows where a program stopped.
void install_crash_handler(std::string const&, std::string const&)
{
}

unsigned long allocated_memory()
{
	return emscripten_get_heap_size();
}
}
