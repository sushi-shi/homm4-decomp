#include "precompiled.h"

#include "game_time.h"

#include <windows.h>
#include <mmsystem.h>

#include "signal.h"
#include "va.h"

VA(0x0071e180, 0x6)
unsigned long get_time()
{
	return timeGetTime();
}

// Dead in retail (never called).
void sleep_for(unsigned long milliseconds)
{
	static t_signal s_signal;

	s_signal.wait(milliseconds);
}
