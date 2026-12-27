// The random sequence of the Microsoft C runtime that the game was linked with. The game calls these instead of
// rand and srand, so that every system draws the same numbers:
//
//     state = state * 214013 + 2531011       (32 bits, wrapping)
//     value = (state >> 16) & 0x7fff
//
// The game links the multithreaded runtime, which keeps one state for each thread, so each task (task.h) has its
// own. A task starts with seed 1 until it calls msvc_srand.
#ifndef PLATFORM_RANDOM_H
#define PLATFORM_RANDOM_H

namespace platform
{
	int const k_msvc_rand_max = 0x7fff;

	int  msvc_rand();
	void msvc_srand(unsigned int seed);
}

#endif
