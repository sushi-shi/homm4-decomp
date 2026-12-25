// The one function of the Miles Sound System that stands in its library and not in mss32.dll. The macro
// AIL_startup() of Mss.h calls it, so that the sound is shut down when the program ends.
#include <stdlib.h>
#include <windows.h>

#include <Mss.h>

static void shut_down()
{
	AIL_shutdown();
}

int __cdecl MSS_auto_cleanup()
{
	return atexit(shut_down);
}
