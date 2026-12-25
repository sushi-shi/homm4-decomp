// Messages for the developers: the debug build sends them to the debugger, the release build writes
// them to a file, if anything still sends them.
#ifndef DEBUG_MESSAGE_H
#define DEBUG_MESSAGE_H

#include "format_string.h"

// Evidence: the four sources that send such a message and debug_message.cpp all have the
// initializers of <iostream> in the game, of all others only 38 have them.
#include <iostream>
#include <string>

void release_debug_close_log();
void release_debug_log_out(std::string text);
void release_debug_open_log();

// Dead in retail (debug build only): the release drops the message with everything in it.
//
// Evidence: all 43 places that catch a std::exception give it a name, for the compiler keeps a
// place on the stack only for a named one, but only the one in t_battlefield::end_combat reads it.
// All 18 sources with such a place have the initializers of <iostream>. So the others name it for
// something that the release dropped. What they said is not known: that we send the text of the
// exception alone is a guess, and so is the name of the macro.
#ifdef _DEBUG
void do_debug_message(std::string const& place, char const* text);

#define DEBUG_MESSAGE(text) do_debug_message(format_string("%s(%d)", __FILE__, __LINE__), text)
#else
#define DEBUG_MESSAGE(text)
#endif

#endif
