#include "precompiled.h"

#include "get_application_guid.h"

#include <stdlib.h>
#include <string>
#include <windows.h>

#include "va.h"
#include "windows_game.h"

// Only the same version of the game can join: the version is added to the first part of the number.
VA(0x007273c0, 0xa3)
_GUID const& get_application_guid()
{
	DATA(0x00a6e300)
	static _GUID guid = { 0x4d4dd3ff, 0xa892, 0x489e, { 0x8f, 0x5f, 0xa8, 0x30, 0x04, 0xf0, 0x0a, 0xa0 } };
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
