#include "precompiled.h"

#include "game_time.h"

#include <windows.h>
#include <mmsystem.h>

#include "signal.h"

unsigned long get_time()
{
	return timeGetTime();
}

// Never called: the game has no caller. The editor uses it between idle updates so that the
// next message can wake the window.
void sleep_for(unsigned long milliseconds)
{
	static t_signal s_signal;

	s_signal.wait_for_message(milliseconds);
}
