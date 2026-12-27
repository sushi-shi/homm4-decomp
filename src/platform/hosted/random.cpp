#include "platform/random.h"

#include <cstdint>

namespace
{
	// The runtime's data of a thread starts the state at 1. Each task of the game is a thread or a fiber of its own
	// (system.h); the fibers of the browser share this one, where only the main one draws.
	thread_local std::uint32_t g_state = 1;
}

void platform::msvc_srand(unsigned int seed)
{
	g_state = seed;
}

int platform::msvc_rand()
{
	g_state = g_state * 214013u + 2531011u;
	return static_cast<int>((g_state >> 16) & k_msvc_rand_max);
}
