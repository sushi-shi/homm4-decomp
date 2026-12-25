#include "precompiled.h"

#include "string_vector.h"

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

// Dead in retail (never read).
DATA(0x0099563c)
char const t_resource_traits<t_string_vector>::prefix[] = "text";
DATA(0x00995644)
char const t_resource_traits<t_string_vector>::extension[] = "txt";

// A number of strings, then each string with its length in front, both in 16 bits.
VA(0x00879b50, 0x251)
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

// Dead in retail (never called):
//
// Evidence: the campaign editor of Complete has it, byte for byte (0x00639900).
bool write(std::streambuf& stream, t_string_vector const& value)
{
	unsigned short count = value.size();
	unsigned short length;
	int            i;

	stream << count;
	for (i = 0; i < count; i++)
	{
		length = value[i].length();
		stream << length;
		stream.sputn(value[i].begin(), length);
	}
	return true;
}

// Dead in retail (never called): the length in 32 bits, then each character by itself.
//
// Evidence: every call stands where the debug build has it. We have no caller, so no
// header declares the two.
bool read(std::streambuf& stream, std::string& result)
{
	int length = get<int>(stream);

	result.resize(length);
	for (std::string::iterator character = result.begin(); character != result.end(); character++)
		*character = get<char>(stream);
	return true;
}

// Dead in retail (never called).
bool write(std::streambuf& stream, std::string const& value)
{
	int length = value.length();

	put(stream, length);
	for (std::string::const_iterator character = value.begin(); character != value.end(); character++)
		put(stream, *character);
	return true;
}
