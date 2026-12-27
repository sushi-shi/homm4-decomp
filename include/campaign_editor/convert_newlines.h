#ifndef CONVERT_NEWLINES_H
#define CONVERT_NEWLINES_H

#include <string>

// The game's texts end a line with a line feed, an edit control of Windows wants a
// carriage return in front of it.
//
// Evidence: the names of the file and of both functions are ours; the object stands between
// convert_16_bit and create_default_army.
std::string add_carriage_returns(std::string const& text);
std::string remove_carriage_returns(std::string const& text);

#endif
