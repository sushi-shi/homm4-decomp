// Linux, and what else follows the XDG folders.
#include "../hosted/host.h"
#include "../hosted/system.h"

#include <SDL3/SDL.h>

#include <filesystem>
#include <fstream>
#include <malloc.h>
#include <thread>

namespace
{
	namespace fs = std::filesystem;

	fs::path home()
	{
		return platform::host::environment("HOME");
	}

	// The port's folder below one of the XDG folders.
	fs::path below(char const* variable, char const* usual)
	{
		std::string const base = platform::host::environment(variable);

		return (base.empty() ? home() / usual : fs::path(base)) / "homm4";
	}

	bool has_the_game(fs::path const& folder)
	{
		std::error_code error;

		for (fs::directory_iterator at(folder, error), end; !error && at != end; at.increment(error))
		{
			if (SDL_strcasecmp(at->path().filename().c_str(), "data") == 0 && at->is_directory(error))
				return true;
		}
		return false;
	}
}

platform::system::t_window_kind const platform::system::k_window = {
	0,
	SDL_SCALEMODE_NEAREST,
	true,
};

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

std::string platform::system::player_folder()
{
	return below("XDG_DATA_HOME", ".local/share").string();
}

// The folder that `nix run .#play` or an earlier start remembered, or the program's own.
std::optional<std::string> platform::system::installed_game()
{
	std::ifstream remembered(below("XDG_CONFIG_HOME", ".config") / "installed-game");
	std::string   folder;

	if (std::getline(remembered, folder) && has_the_game(folder))
		return folder;
	if (char const* own = SDL_GetBasePath(); own != nullptr && has_the_game(own))
		return std::string(own);
	return std::nullopt;
}

unsigned long platform::system::allocated_memory()
{
	struct mallinfo2 const info = mallinfo2();

	return info.arena + info.hblkhd;
}
