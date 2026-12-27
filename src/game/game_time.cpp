#include "precompiled.h"

#include "game_time.h"

#include <windows.h>
#include <mmsystem.h>

#include "signal.h"

u32 get_time()
{
	return timeGetTime();
}

// Never called.
void sleep_for(u32 milliseconds)
{
	static t_signal s_signal;

	s_signal.wait(milliseconds);
}
