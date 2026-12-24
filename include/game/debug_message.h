// Messages for the developers. The release build writes them to a file, if anything still sends them.
#ifndef DEBUG_MESSAGE_H
#define DEBUG_MESSAGE_H

#include <string>

void release_debug_close_log();
void release_debug_log_out(std::string text);
void release_debug_open_log();

#endif
