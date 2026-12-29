// Waiting and sound latency on desktop systems.
#include "../hosted/system.h"

#include <SDL3/SDL.h>

#include <thread>

void platform::system::sleep_until(std::chrono::steady_clock::time_point moment)
{
	std::this_thread::sleep_until(moment);
}

void platform::system::rest_until(std::chrono::steady_clock::time_point moment)
{
	auto const left = moment - std::chrono::steady_clock::now();

	if (left <= std::chrono::nanoseconds(0))
		return;
	// SDL counts in whole milliseconds; the rest of the last one is slept.
	auto const whole = std::chrono::duration_cast<std::chrono::milliseconds>(left).count();

	if (whole == 0)
		std::this_thread::sleep_until(moment);
	else
		SDL_WaitEventTimeout(nullptr, static_cast<Sint32>(whole));
}

// The system runs beside the program.
void platform::system::give_turn()
{
}

void platform::system::set_sdl_hints()
{
	// About 12 ms a block: a sound starts with what is seen.
	SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
}
