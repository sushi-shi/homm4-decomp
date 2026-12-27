// The end of the program on Linux. The game ends with exit(), from deep inside its loops. The C library then runs
// what was registered for the end, the latest first: the libraries that draw for SDL end themselves, and only
// then go the game's global objects, some of which still wait for a task, which lets the platform show the screen.
// So the window is taken down first, while everything below it is alive. The link sends every exit() of the
// program here (platform.cmake).
#include "../hosted/window.h"

extern "C"
{
	[[noreturn]] void __real_exit(int status);

	[[noreturn]] void __wrap_exit(int status)
	{
		platform::window::take_down();
		__real_exit(status);
	}
}
