#include "precompiled.h"

#include "string_vector.h"

#include "resource_traits.h"
#include "streambuf_operators.h"

// Never read.
char const t_resource_traits<t_string_vector>::prefix[] = "text";
char const t_resource_traits<t_string_vector>::extension[] = "txt";

// A number of strings, then each string with its length in front, both in 16 bits.
bool read(std::streambuf& stream, t_string_vector& result)
{
	unsigned short count;
	unsigned short length;
	int            i;

	stream >> count;
	result.resize(count);
	for (i = 0; i < count; i++)
	{
		stream >> length;
		result[i].resize(length);
		if (stream.sgetn(result[i].begin(), length) != length)
			return false;
	}
	return true;
}

// Never called.
bool write(std::streambuf& stream, t_string_vector const& strings)
{
	unsigned short count = strings.size();
	unsigned short length;
	int            i;

	stream << count;
	for (i = 0; i < count; i++)
	{
		length = strings[i].length();
		stream << length;
		stream.sputn(strings[i].begin(), length);
	}
	return true;
}

// Never called: the length in 32 bits, then each character by itself.
bool read(std::streambuf& stream, std::string& result)
{
	int length = get<int>(stream);

	result.resize(length);
	for (std::string::iterator character = result.begin(); character != result.end(); character++)
		*character = get<char>(stream);
	return true;
}

// Never called.
bool write(std::streambuf& stream, std::string const& text)
{
	int length = text.length();

	put(stream, length);
	for (std::string::const_iterator character = text.begin(); character != text.end(); character++)
		put(stream, *character);
	return true;
}
