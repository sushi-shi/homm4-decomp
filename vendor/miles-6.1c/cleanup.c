/*
 * The one function of the Miles Sound System that is not in Mss32.dll but in the import library, mss32.lib: the macro
 * AIL_startup in Mss.h calls it before it starts the library, so that the program shuts Miles down by itself when it ends.
 *
 * MSS_auto_cleanup and AIL_shutdown are the maker's names, from Mss.h. MSS_cleanup is a name of ours.
 */
#include <stdlib.h>

#include "../../include/game/va.h"

/* Not as in Mss.h, which declares it __declspec(dllimport): the program calls it through the library's thunk. */
void __stdcall AIL_shutdown(void);

static void __cdecl MSS_cleanup(void);

VA(0x008d9860, 0x10)
int __cdecl MSS_auto_cleanup(void)
{
	atexit(MSS_cleanup);
	return 0;
}

VA(0x008d9870, 0x5)
static void __cdecl MSS_cleanup(void)
{
	AIL_shutdown();
}
