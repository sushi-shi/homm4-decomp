#include "precompiled.h"

#include "string_vector.h"

#include "streambuf_operators.h"
#include "va.h"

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
		stream.sputn(value[i].c_str(), length);
	}
	return true;
}
