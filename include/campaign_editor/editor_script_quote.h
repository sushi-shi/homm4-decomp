// The descriptions of actions and expressions put single quotes around a variable name.
//
// Evidence: the two objects have local copies at 0x00598be0 and 0x005a87c0.
#ifndef EDITOR_SCRIPT_QUOTE_H
#define EDITOR_SCRIPT_QUOTE_H

#include <string>

static std::string quote(std::string const& text)
{
	std::string result;

	result.reserve(text.size() + 2);
	result += '\'';
	result += text;
	result += '\'';
	return result;
}

#endif
