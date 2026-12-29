// Parts of the desktop port that depend on the host.
#ifndef PLATFORM_DESKTOP_H
#define PLATFORM_DESKTOP_H

#include "fixed_ints.h"

#include <cstdint>
#include <filesystem>

namespace platform::desktop
{
	std::filesystem::path configuration_folder();

	// Writing a crash report in a signal handler.
	void put(i32 descriptor, char const* text);
	void put_number(i32 descriptor, std::uint64_t value, u32 base);
	void describe_addresses(i32 descriptor);
}

#endif
