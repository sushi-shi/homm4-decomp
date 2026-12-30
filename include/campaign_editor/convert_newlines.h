#ifndef CONVERT_NEWLINES_H
#define CONVERT_NEWLINES_H

#include <string>

// The game's texts end a line with a line feed, an edit control of Windows wants a
// carriage return in front of it.
std::string add_carriage_returns(std::string const& text);
std::string remove_carriage_returns(std::string const& text);

#endif
