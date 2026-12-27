#include "precompiled.h"

#include "debug_message.h"

#include <fstream>

#include "platform/file.h"
#include "platform/notice.h"

// Never called.
void do_debug_message(std::string const& place, char const* text)
{
	platform::debug_output((place + " : " + text + "\n").c_str());
}

std::ofstream debug_logfile;

// Never called.
void release_debug_open_log()
{
	debug_logfile.clear();
	debug_logfile.open(platform::file_to_write("debug.log").c_str());
}

// Never called.
void release_debug_log_out(std::string text)
{
	debug_logfile << text;
}

// Never called.
void release_debug_close_log()
{
	debug_logfile.close();
}
