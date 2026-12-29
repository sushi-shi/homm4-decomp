// The game's files.
//
// The game names a file the way Windows does: with either separator, in any letter case, and relative to its current
// folder, as "data\\high_scores.dat" for the file installed as Data/high_scores.dat. Such a game path has two roots:
//
//     game path          games\autosave.h4s
//     player's folder    <HOMM4_USER_DATA>/games/autosave.h4s     everything the game writes
//     installed game     <HOMM4_DATA>/Data/heroes4.h4r            read when the first has no such file
//
// Each part of a path matches its folder entry without regard to ASCII case; the exact spelling wins. The installed
// game is never written. The current folder is the platform's own: the process stays where it was started.
#ifndef PLATFORM_FILE_H
#define PLATFORM_FILE_H

#include <stdio.h>
#include <time.h>

#include <string>

#include "fixed_ints.h"

namespace platform
{
	// fopen of a game path, with fopen's modes. A mode that writes ("w", "a", "w+") makes the file in the player's
	// folder, and the folders above it. "r+" of an installed file opens it for reading only.
	FILE* open_file(char const* path, char const* mode);

	// The host's name of a game path, for a stream of the C++ library:
	//
	//     std::ifstream stream(platform::file_to_read(name).c_str(), std::ios::binary);
	//
	// file_to_read names the existing file, the player's before the installed one; if there is none, a name that
	// does not exist, so that the open fails as it did. file_to_write names the file in the player's folder and
	// makes the folders above it. file_to_update does that for a file that is read and written in place: if only
	// the installed game has it, the player's folder gets a copy first.
	std::string file_to_read(char const* path);
	std::string file_to_write(char const* path);
	std::string file_to_update(char const* path);

	// The editor offers both Maps folders even when the player already has maps.
	std::string installed_maps();
	bool belongs_to_installation(std::string const& host_path);

	// remove and rename. Both leave the installed game as it is: an installed file that is deleted stays, until the
	// player's folder has one of its name, which then is the one the game sees; an installed file that is renamed
	// is copied to the new name in the player's folder. False if there is no such file.
	bool delete_file(char const* path);
	bool rename_file(char const* from, char const* to);

	// _getcwd and _chdir. The top of the game's folders is "C:\\Heroes4".
	std::string current_folder();
	bool        change_folder(char const* path);

	// _findfirst, _findnext and _findclose: the entries of the current folder, or of the folder a pattern names,
	// whose names match its last part ("*.*", "*.h4d"). Both roots are listed, the player's entry hiding the
	// installed one of the same name, in the order of the upper-case names. "." and ".." come first, except at the top
	// of the game's folders, which is like the root of a drive.
	struct t_found_file
	{
		char     name[260];
		bool     is_folder;
		time_t   time_write;
		u32 size;
	};

	struct t_file_search;

	// Null if nothing matches.
	t_file_search* find_first(char const* pattern, t_found_file& found);
	bool           find_next(t_file_search* search, t_found_file& found);
	void           close_find(t_file_search* search);
}

#endif
