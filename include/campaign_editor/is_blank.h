#ifndef IS_BLANK_H
#define IS_BLANK_H

#include <algorithm>
#include <ctype.h>
#include <string>

#include "fixed_ints.h"

// True if nothing of the text can be seen: it is empty, or all of it is white space.
inline bool is_blank(std::string const& text)
{
	return std::all_of(text.begin(), text.end(), [](char character) { return isspace(u8(character)) != 0; });
}

#endif
