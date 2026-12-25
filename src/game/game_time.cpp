#include "precompiled.h"

#include "game_time.h"

#include <windows.h>
#include <mmsystem.h>

#include "signal.h"

unsigned long get_time()
{
	return timeGetTime();
}

// Never called.
void sleep_for(unsigned long milliseconds)
{
	static t_signal s_signal;

	s_signal.wait(milliseconds);
}
