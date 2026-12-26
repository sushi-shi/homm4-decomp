// Messages for the developers.
#ifndef DEBUG_MESSAGE_H
#define DEBUG_MESSAGE_H

#include "format_string.h"

#include <iostream>
#include <string>

void release_debug_close_log();
void release_debug_log_out(std::string text);
void release_debug_open_log();

// Debug only: the release drops the message with everything in it.
#ifdef _DEBUG
void do_debug_message(std::string const& place, char const* text);

#define DEBUG_MESSAGE(text) do_debug_message(format_string("%s(%d)", __FILE__, __LINE__), text)
#else
#define DEBUG_MESSAGE(text)
#endif

#endif
