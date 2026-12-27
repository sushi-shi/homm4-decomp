#include "precompiled.h"

#include "game_time.h"

#include "platform/clock.h"

#include "signal.h"

u32 get_time()
{
	return platform::milliseconds();
}

// Never called.
void sleep_for(u32 milliseconds)
{
	static t_signal s_signal;

	s_signal.wait(milliseconds);
}
