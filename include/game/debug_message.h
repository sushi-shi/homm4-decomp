// Messages for the developers: the debug build sends them to the debugger, the release build writes
// them to a file, if anything still sends them.
#ifndef DEBUG_MESSAGE_H
#define DEBUG_MESSAGE_H

#include "format_string.h"

// Evidence: every source that sends such a message has the initializers of <iostream> in the game,
// and so has debug_message.cpp. Of all others only 18 have them.
#include <iostream>
#include <string>

void release_debug_close_log();
void release_debug_log_out(std::string text);
void release_debug_open_log();

// Dead in retail (debug build only): the release drops the message with everything in it.
//
// Evidence: all 43 places that catch a std::exception give it a name, for the compiler keeps a
// place on the stack only for a named one, but only the one in t_battlefield::end_combat reads it.
// All 18 sources with such a place have the initializers of <iostream>. So most likely the others
// used it in a message that the release dropped. What it said is not known: that we send the text
// of the exception alone is a guess, and so is the name of the macro.
#ifdef _DEBUG
void do_debug_message(std::string const& place, char const* text);

#define DEBUG_MESSAGE(text) do_debug_message(format_string("%s(%d)", __FILE__, __LINE__), text)
#else
#define DEBUG_MESSAGE(text)
#endif

#endif
