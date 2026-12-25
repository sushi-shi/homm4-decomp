#include "precompiled.h"

#include "debug_message.h"

#include "va.h"

#include <fstream>
#include <windows.h>

// Dead in retail (never called):
//
// Evidence: size and calls are those of the debug build. The two texts between and behind the
// parts are a guess, in the form that the output window of Visual C++ can follow. The first is
// not ": ": in Complete that string belongs to mage_guild_window, a later unit.
// The release compiled the function, too: OutputDebugStringA stands in the game's import table at
// the place of this unit, and nothing else in front of profile.cpp uses it.
void do_debug_message(std::string const& place, char const* text)
{
	OutputDebugString((place + " : " + text + "\n").c_str());
}

DATA(0x00ab6038)
std::ofstream debug_logfile;

// Dead in retail (never called):
//
// Evidence: that the unit opens a file is known from the initializer of codecvt's id, the last one
// of the unit. The name of the file is ours.
void release_debug_open_log()
{
	debug_logfile.clear();
	debug_logfile.open("debug.log");
}

// Dead in retail (never called).
void release_debug_log_out(std::string text)
{
	debug_logfile << text;
}

// Dead in retail (never called).
void release_debug_close_log()
{
	debug_logfile.close();
}
