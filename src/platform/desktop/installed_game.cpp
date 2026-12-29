// Both the game and the editor remember the installation selected on the first start.
#include "desktop.h"

#include "../hosted/host.h"
#include "../hosted/system.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <fstream>
#include <future>
#include <optional>

namespace
{
	namespace fs = std::filesystem;
	using t_choice = std::optional<fs::path>;

	t_choice entry(fs::path const& folder, char const* name)
	{
		std::error_code error;

		for (fs::directory_iterator at(folder, error), end; !error && at != end; at.increment(error))
		{
			if (SDL_strcasecmp(at->path().filename().c_str(), name) == 0)
				return at->path();
		}
		return std::nullopt;
	}

	bool has_game(fs::path const& folder)
	{
		t_choice const data = entry(folder, "Data");

		return data && entry(*data, "heroes4.h4r") && entry(*data, "text.h4r");
	}

	// SDL may deliver the choice from another thread.
	void SDLCALL chosen(void* target, char const* const* names, i32)
	{
		t_choice choice;

		if (names == nullptr)
			platform::host::log("Cannot open the folder dialog: %s", SDL_GetError());
		else if (*names != nullptr)
			choice = *names;
		static_cast<std::promise<t_choice>*>(target)->set_value(choice);
	}

	t_choice ask()
	{
		for (;;)
		{
			std::promise<t_choice> promise;
			auto answer = promise.get_future();

			SDL_ShowOpenFolderDialog(chosen, &promise, nullptr, nullptr, false);
			while (answer.wait_for(std::chrono::milliseconds(10)) != std::future_status::ready)
				SDL_PumpEvents();

			t_choice folder = answer.get();

			if (!folder || has_game(*folder))
				return folder;
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Heroes IV",
				"Choose your installed Heroes IV Complete folder. It contains Data and Maps.", nullptr);
		}
	}
}

std::optional<std::string> platform::system::installed_game()
{
	fs::path const file = desktop::configuration_folder() / "installed-game";
	std::ifstream  remembered(file);
	std::string    folder;

	if (std::getline(remembered, folder) && has_game(folder))
		return folder;
	if (char const* own = SDL_GetBasePath())
	{
		fs::path const base(own);

		if (has_game(base))
			return base.string();
		// In an application bundle SDL gives the Resources folder.
		if (base.parent_path().filename() == "Resources" && has_game(base / "../../.."))
			return (base / "../../..").lexically_normal().string();
	}
	if (host::unattended() || !SDL_InitSubSystem(SDL_INIT_VIDEO))
		return std::nullopt;

	t_choice const choice = ask();

	SDL_QuitSubSystem(SDL_INIT_VIDEO);
	if (!choice)
		return std::nullopt;

	std::error_code error;

	fs::create_directories(file.parent_path(), error);
	std::ofstream out(file);

	if (!(out << choice->string() << '\n').flush())
		host::log("Cannot remember the installed game in %s", file.c_str());
	return choice->string();
}
