#include "precompiled.h"

#include "game_time.h"

#include "platform/clock.h"

#include "signal.h"

unsigned long get_time()
{
	return platform::milliseconds();
}

// Never called.
void sleep_for(unsigned long milliseconds)
{
	static t_signal s_signal;

	s_signal.wait(milliseconds);
}
