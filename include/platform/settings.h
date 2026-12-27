// The game's settings: named numbers and texts under a key such as
// "SOFTWARE\\New World Computing\\Heroes of Might and Magic IV". The original keeps them in the registry, for the
// current user or for the whole computer. The port keeps the same keys and values in registry.reg in the player's
// folder, in the text that Windows' REGEDIT exports and imports.
#ifndef PLATFORM_SETTINGS_H
#define PLATFORM_SETTINGS_H

#include <string>

#include "fixed_ints.h"

namespace platform
{
	enum t_settings_root
	{
		k_settings_user,     // HKEY_CURRENT_USER
		k_settings_computer  // HKEY_LOCAL_MACHINE
	};

	// False, with the value unchanged, if there is no such setting or it is of the other kind.
	bool read_setting(t_settings_root root, char const* key, char const* name, i32& value);
	bool read_setting(t_settings_root root, char const* key, char const* name, std::string& value);

	void write_setting(t_settings_root root, char const* key, char const* name, i32 value);
	void write_setting(t_settings_root root, char const* key, char const* name, char const* value);
}

#endif
