#include "precompiled.h"

#include "streambuf_operators.h"

#include <algorithm>

#include "va.h"

// Evidence: both functions were folded into this one.
VA(0x00879410, 0x6)
char const* t_streambuf_read_failure::what() const
{
	return "";
}

char const* t_streambuf_write_failure::what() const
{
	return "";
}

VA(0x00879420, 0x1d6)
bool read_string16(std::streambuf& stream, std::string& result)
{
	unsigned short length;

	if (read(stream, &length, sizeof(length)) != sizeof(length))
		return false;

	std::string           buffer(length, '\0');
	std::string::iterator output = buffer.begin();
	char                  chunk[512];

	while (length > 0)
	{
		unsigned short chunk_length = length > sizeof(chunk) ? sizeof(chunk) : length;

		if (read(stream, chunk, chunk_length) != chunk_length)
			return false;
		std::copy(chunk, chunk + chunk_length, output);
		output += chunk_length;
		length -= chunk_length;
	}
	result.swap(buffer);
	return true;
}
