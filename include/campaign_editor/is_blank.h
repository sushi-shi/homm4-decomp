#ifndef IS_BLANK_H
#define IS_BLANK_H

#include <algorithm>
#include <ctype.h>
#include <functional>
#include <string>

// True if nothing of the text can be seen: it is empty, or all of it is white space.
//
// Evidence: the names of the file and of the function are ours. Dialogs of gateways, heroes,
// towns and campaigns have its code inside, each with a second call of end() behind the loop.
inline bool is_blank(std::string const& text)
{
	return std::find_if(text.begin(), text.end(), std::not1(std::ptr_fun(isspace))) == text.end();
}

#endif
