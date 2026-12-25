// Messages for the developers: the debug build sends them to the debugger, the release build writes
// them to a file, if anything still sends them.
#ifndef DEBUG_MESSAGE_H
#define DEBUG_MESSAGE_H

#include "format_string.h"

// Evidence: the four sources that send such a message and debug_message.cpp all have the
// initializers of <iostream> in the game, of all others only 38 have them.
#include <iostream>
#include <string>

void do_debug_message(std::string const& place, char const* text);
void release_debug_close_log();
void release_debug_log_out(std::string text);
void release_debug_open_log();

// The name of the macro is ours.
#ifdef _DEBUG
#define DEBUG_MESSAGE(text) do_debug_message(format_string("%s(%d)", __FILE__, __LINE__), text)
#else
#define DEBUG_MESSAGE(text)
#endif

#endif
