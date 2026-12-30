// A text in one line: the characters that a line cannot hold stand in it as a backslash and a
// letter, as in C.
#ifndef ESCAPE_SEQUENCES_H
#define ESCAPE_SEQUENCES_H

#include <string>

std::string add_escape_sequences(std::string const& text);
std::string remove_escape_sequences(std::string const& text);

#endif
