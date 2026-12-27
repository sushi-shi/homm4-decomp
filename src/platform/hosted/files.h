// The game's file system on the host (platform/file.h has the picture). A path that starts with '/' is a host path
// and is only matched for case.
#ifndef PLATFORM_HOSTED_FILES_H
#define PLATFORM_HOSTED_FILES_H

#include <cstdint>
#include <ctime>
#include <optional>
#include <string>
#include <vector>

namespace platform::files
{
	// The host path of an existing file or folder, or nothing if neither root has one.
	std::optional<std::string> for_reading(char const* game_path);

	// The host path to create or replace a file at: in the player's folder, with the spelling of the folders that
	// exist, and any that do not are made.
	std::string for_writing(char const* game_path);

	// True when the host path is inside the installed game.
	bool in_installed_game(std::string const& host_path);

	// The entries of the folder of a pattern such as "maps\\*.h4c" whose names match its last part (* and ?, ASCII
	// case ignored), from both roots; a name in the player's folder hides the same one installed.
	struct t_entry
	{
		std::string   name;
		bool          is_folder = false;
		std::uint64_t size = 0;
		std::time_t   modified = 0;
	};

	std::vector<t_entry> list(char const* game_pattern);
}

#endif
