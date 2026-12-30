#ifndef IS_BLANK_H
#define IS_BLANK_H

#include <algorithm>
#include <ctype.h>
#include <functional>
#include <string>

// True if nothing of the text can be seen: it is empty, or all of it is white space.
inline bool is_blank(std::string const& text)
{
	return std::find_if(text.begin(), text.end(), std::not1(std::ptr_fun(isspace))) == text.end();
}

#endif
