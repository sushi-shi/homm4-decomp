// Application bundles run with no working directory chosen by the player.
#include "../desktop/desktop.h"
#include "../hosted/host.h"
#include "../hosted/system.h"

#include <mach-o/dyld.h>
#include <malloc/malloc.h>

namespace
{
	// A signal handler cannot ask the loader.
	std::uintptr_t const g_load_address = reinterpret_cast<std::uintptr_t>(_dyld_get_image_header(0));
	char const* const g_program = _dyld_get_image_name(0);
}

platform::system::t_window_kind const platform::system::k_window = {
	SDL_WINDOW_HIGH_PIXEL_DENSITY,
	SDL_SCALEMODE_NEAREST,
	true,
};

std::filesystem::path platform::desktop::configuration_folder()
{
	return std::filesystem::path(host::environment("HOME")) / "Library/Application Support/homm4";
}

std::string platform::system::player_folder()
{
	return desktop::configuration_folder().string();
}

u32 platform::system::allocated_memory()
{
	malloc_statistics_t statistics{};

	malloc_zone_statistics(nullptr, &statistics);
	return static_cast<u32>(statistics.size_allocated);
}

void platform::desktop::describe_addresses(i32 descriptor)
{
	put(descriptor, "atos -o \"");
	put(descriptor, g_program);
	put(descriptor, "\" -l ");
	put_number(descriptor, g_load_address, 16);
	put(descriptor, " <address> names the lines.\n");
}
