// The end of the program on Linux. The game ends with exit(), from deep inside its loops. The C library then runs
// what was registered for the end, the latest first: the libraries that draw for SDL end themselves, and only
// then go the game's global objects, some of which still wait for a task, which lets the platform show the screen.
// So the window is taken down first, while everything below it is alive. The link sends every exit() of the
// program here (platform.cmake).
#include "../hosted/window.h"

#include "fixed_ints.h"

extern "C"
{
	[[noreturn]] void __real_exit(i32 status);

	[[noreturn]] void __wrap_exit(i32 status)
	{
		platform::window::take_down();
		__real_exit(status);
	}
}
