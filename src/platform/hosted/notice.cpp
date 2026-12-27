// Notices outside the game's screen (platform/notice.h).
#include "platform/notice.h"

#include "host.h"

#include <SDL3/SDL.h>

#include <cstdio>

void platform::show_notice(char const* text, char const* caption)
{
	host::log("%s: %s", caption, text);
	// A player would have to click it away before the game goes on.
	if (host::unattended())
	{
		report("notice", "a player would see this box: %s: %s", caption, text);
		return;
	}
	if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, caption, text, nullptr))
		report("notice", "cannot be shown: %s", SDL_GetError());
}

void platform::debug_output(char const* text)
{
	if (!host::environment("HOMM4_DEBUG_OUTPUT").empty())
		std::fputs(text, stderr);
}

bool platform::run_program(char const* command_line)
{
	report("program", "%s is a program for Windows", command_line);
	return false;
}
