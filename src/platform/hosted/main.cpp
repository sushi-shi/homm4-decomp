// The program's entry: the platform starts, then the game's own entry runs, as WinMain did on Windows.
#include "host.h"

#include "platform/window.h"

#include <cstdlib>
#include <string>

int main(int argc, char** argv)
{
	if (!platform::host::startup())
		return 1;
	std::atexit(platform::host::shutdown);

	// The game reads its command line as Windows passes it: the arguments after the program's name, with spaces
	// between them.
	std::string command_line;

	for (int i = 1; i < argc; ++i)
	{
		if (i > 1)
			command_line += ' ';
		command_line += argv[i];
	}
	// exit, as returning from main would: in the browser it is the call that runs the functions of atexit on the
	// game's stack.
	std::exit(game_main(command_line.c_str()));
}
