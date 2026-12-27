// How much memory there is. The game sizes its caches by the first number and shows the second to its developers.
#ifndef PLATFORM_MEMORY_H
#define PLATFORM_MEMORY_H

namespace platform
{
	// The memory of the computer, in bytes. The port always says 1 GB, so that the caches are the same on every
	// host: 128 MB.
	unsigned long total_memory();

	// The bytes that the program has taken from the system.
	unsigned long allocated_memory();
}

#endif
