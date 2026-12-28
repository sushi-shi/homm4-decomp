#include "precompiled.h"

#include "game_time.h"

#include <windows.h>
#include <mmsystem.h>

#include "signal.h"

VA(0x0071e180, 0x6)
unsigned long get_time()
{
	return timeGetTime();
}

// Dead in retail (never called): the game has no caller. The editor uses it between
// idle updates so that the next message can wake the window.
//
// Evidence: the call at 0x005c2dd6 in the editor goes to wait_for_message at 0x0062c5c0.
void sleep_for(unsigned long milliseconds)
{
	static t_signal s_signal;

	s_signal.wait_for_message(milliseconds);
}
