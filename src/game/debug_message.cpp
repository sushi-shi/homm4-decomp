#include "precompiled.h"

#include "debug_message.h"

#include "va.h"

#include <fstream>
#include <iostream>

DATA(0x00ab6038)
std::ofstream debug_logfile;

// Dead in retail (never called):
//
// Evidence: that the unit opens a file is known from the initializer of codecvt's id, the last one of the unit. The name of the
// file is ours. 2002 has another function in front of it that we lack, do_debug_message(std::string const&, char const*).
void release_debug_open_log()
{
	debug_logfile.clear();
	debug_logfile.open("debug.log");
}

// Dead in retail (never called):
void release_debug_log_out(std::string text)
{
	debug_logfile << text;
}

// Dead in retail (never called):
void release_debug_close_log()
{
	debug_logfile.close();
}
