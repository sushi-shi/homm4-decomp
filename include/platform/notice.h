// What the system tells the player or the developer outside the game's own screen.
#ifndef PLATFORM_NOTICE_H
#define PLATFORM_NOTICE_H

namespace platform
{
	// A message box with an OK button. Returns when the player has read it. The text also goes to the log; when
	// nobody is at the controls it goes only there, and the run fails.
	void show_notice(char const* text, char const* caption);

	// A line for the developer (OutputDebugString): the log, if HOMM4_DEBUG_OUTPUT is set.
	void debug_output(char const* text);

	// Starts another program (CreateProcess). The port starts none: it reports the command line and returns false.
	bool run_program(char const* command_line);

	// The port cannot do something that the game asked for. Nothing is dropped without a word: the line goes to the
	// log, once for each kind, and a run without a person that made such a report ends with status 70.
	void report(char const* kind, char const* format, ...);
}

#endif
