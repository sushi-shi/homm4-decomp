// The descriptions of actions and expressions put single quotes around a variable name.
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
