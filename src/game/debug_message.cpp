#include "precompiled.h"

#include "debug_message.h"

#include <fstream>
#include <iostream>
#include <windows.h>

// Never called.
void do_debug_message(std::string const& place, char const* text)
{
	OutputDebugString((place + " : " + text + "\n").c_str());
}

std::ofstream debug_logfile;

// Never called.
void release_debug_open_log()
{
	debug_logfile.clear();
	debug_logfile.open("debug.log");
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
