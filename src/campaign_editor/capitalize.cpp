#include "stdafx.h"

#include "capitalize.h"

#include <ctype.h>

VA(0x00492660, 0x21f)
std::string capitalize(std::string const& text)
{
	std::string result;

	result.reserve(text.size());

	std::string::const_iterator i = text.begin();
	std::string::const_iterator end = text.end();

	while (i != end)
	{
		while (i != end && !isalnum(*i))
			result += *i++;
		if (i == end)
			break;
		result += toupper(*i++);
		while (i != end && isalnum(*i))
			result += *i++;
	}
	return result;
}
