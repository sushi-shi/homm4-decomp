// The game's clock and the time of day.
//
// Under a replay of recorded input the clock is virtual: it starts at a fixed value and moves only when the game
// waits (docs/porting.md). The time of day then starts at a fixed date and follows that clock, and every file is as
// old as that date.
#ifndef PLATFORM_CLOCK_H
#define PLATFORM_CLOCK_H

#include <stdint.h>
#include <time.h>

namespace platform
{
	// Counts as Windows' timeGetTime does and starts again at 0 after 49 days.
	uint32_t milliseconds();

	// Waits at least that long. The game's other tasks run meanwhile; a sleep of 0 only lets them run.
	void sleep(uint32_t milliseconds);

	// The C library's time(): seconds since 1970.
	time_t current_time();

	// The C library's localtime(), without its shared buffer. Under a replay the zone is UTC.
	tm local_time(time_t time);
}

#endif
