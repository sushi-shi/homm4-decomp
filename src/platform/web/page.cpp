// What the page sees of the program in the browser (web/shell.html).
#include "fixed_ints.h"

#include "../hosted/window.h"

#include <emscripten.h>
#include <wasi/api.h>

#include <cstdio>

extern "C"
{
	void homm4_exited(i32 status, i32 at_once);
	void __funcs_on_exit(void);
	[[noreturn]] void __real___wasi_proc_exit(__wasi_exitcode_t status);

	// The game's exit, and the end of main (hosted/main.cpp). Emscripten's own exit runs the functions of atexit only
	// if nothing waits for the browser, which with Asyncify's fibers is never, and then from the runtime, where they
	// could no longer wait for the game's tasks or the browser. So they run here, on the game's stack, as on
	// Windows; the page hears of the end, and the runtime's exit finds nothing left to do.
	[[noreturn]] void __wrap_exit(i32 status)
	{
		__funcs_on_exit();
		std::fflush(nullptr);
		homm4_exited(status, 0);
		emscripten_force_exit(status);
		__builtin_unreachable();
	}

	// _Exit, which a replay's exit line calls, ends at once without the functions of atexit, as on Linux; the page
	// hears of it too.
	[[noreturn]] void __wrap___wasi_proc_exit(__wasi_exitcode_t status)
	{
		homm4_exited(static_cast<i32>(status), 1);
		__real___wasi_proc_exit(status);
	}

	// Writes the game's screen as a BMP file of the browser's file system, as a replay's shot line does, for a test
	// that drives the page with real input (web/test/browser-test.mjs). The page may call it while the program waits
	// for the browser.
	EMSCRIPTEN_KEEPALIVE void homm4_save_screen(char const* path)
	{
		platform::window::save_screen_in_handler(path);
	}
}
