#include "stdafx.h"

#include "convert_newlines.h"

// Evidence: both functions name one text in .data, so it is an array that is not const; a text of
// each function's own would stand there twice, and a constant array in .rdata.
DATA_AT(0x007e876c)
static char k_windows_newline[] = "\r\n";

// The text with a carriage return in front of every line feed, for an edit control.
VA(0x00496ca0, 0x2ab)
std::string add_carriage_returns(std::string const& text)
{
	std::string::size_type end = text.find('\n');

	if (end == std::string::npos)
		return text;

	std::string            result;
	std::string::size_type start = 0;

	do
	{
		result.append(text, start, end - start);
		result.append(k_windows_newline);
		start = end + 1;
		end = text.find('\n', start);
	} while (end != std::string::npos);
	result.append(text, start, std::string::npos);
	return result;
}

// The text of an edit control as the game keeps it: every carriage return with its line
// feed becomes a line feed.
VA(0x00496f50, 0x295)
std::string remove_carriage_returns(std::string const& text)
{
	std::string::size_type end = text.find(k_windows_newline);

	if (end == std::string::npos)
		return text;

	std::string            result;
	std::string::size_type start = 0;

	do
	{
		result.append(text, start, end - start);
		result += '\n';
		start = end + 2;
		end = text.find(k_windows_newline, start);
	} while (end != std::string::npos);
	result.append(text, start, std::string::npos);
	return result;
}
