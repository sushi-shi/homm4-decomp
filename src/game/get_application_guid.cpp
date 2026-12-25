#include "precompiled.h"

#include "get_application_guid.h"

#include <stdlib.h>
#include <string>
#include <windows.h>

#include "installed_expansion.h"
#include "va.h"
#include "windows_game.h"

// Only the same version of the game can join: the version is added to the first part of the number.
VA(0x007273c0, 0xa3)
GUID const& get_application_guid()
{
	DATA(0x00a6e300)
	static GUID guid = { 0x4d4dd3ff, 0xa892, 0x489e, { 0x8f, 0x5f, 0xa8, 0x30, 0x04, 0xf0, 0x0a, 0xa0 } };
	DATA(0x00abad6c)
	static bool is_initialized = false;

	if (!is_initialized)
	{
		std::string version = get_product_version();
		char*       end;
		long        major = strtol(version.c_str(), &end, 10);

		end++;

		long minor = strtol(end, &end, 10);

		minor += major << 16;
		guid.Data1 += minor;
		is_initialized = true;
	}
	return guid;
}

// No evidence names the unit of this function. It is none of those that call it: they would expand it.
//
// Evidence: folded with t_adv_blacksmith_base::get_version.
int get_installed_expansion()
{
	return 2;
}
