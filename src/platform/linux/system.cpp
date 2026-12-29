// Linux, and what else follows the XDG folders.
#include "../desktop/desktop.h"
#include "../hosted/host.h"
#include "../hosted/system.h"

#include <SDL3/SDL.h>

#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <malloc.h>
#include <unistd.h>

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
}

platform::system::t_window_kind const platform::system::k_window = {
	0,
	SDL_SCALEMODE_NEAREST,
	true,
};

std::string platform::system::player_folder()
{
	return below("XDG_DATA_HOME", ".local/share").string();
}

fs::path platform::desktop::configuration_folder()
{
	return below("XDG_CONFIG_HOME", ".config");
}

u32 platform::system::allocated_memory()
{
	struct mallinfo2 const info = mallinfo2();

	return info.arena + info.hblkhd;
}

// The executable mappings place the addresses of the backtrace.
void platform::desktop::describe_addresses(i32 descriptor)
{
	put(descriptor, "Executable mappings:\n");

	i32 const   maps = open("/proc/self/maps", O_RDONLY);
	static char line[1024];
	std::size_t length = 0;

	for (char byte; read(maps, &byte, 1) == 1;)
	{
		if (length + 1 < sizeof(line))
			line[length++] = byte;
		if (byte != '\n')
			continue;
		line[length] = 0;
		length = 0;
		// "start-end perms ...": the third letter of perms is x.
		char const* permissions = std::strchr(line, ' ');

		if (permissions != nullptr && std::strlen(permissions) > 3 && permissions[3] == 'x')
			put(descriptor, line);
	}
	close(maps);
	put(descriptor, "\naddr2line -f -C -e heroes4 <offset> names the lines.\n");
}
