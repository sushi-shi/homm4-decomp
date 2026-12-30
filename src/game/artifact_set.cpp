#include "precompiled.h"

#include "artifact_set.h"

#include <string.h>

#include "owned_ptr.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 0;
	int const k_bits_per_byte = 8;
}

VA(0x005515c0, 0x8b)
bool t_artifact_set::read(std::streambuf& stream, bool default_value)
{
	int count;

	if (!read_impl(stream, count))
		return false;
	for (; count < size(); count++)
		set(count, default_value);
	return true;
}

VA(0x00551650, 0x19e)
bool t_artifact_set::read(std::streambuf& stream, t_handler_2<t_artifact_type, bool&> get_default)
{
	int count;

	if (!read_impl(stream, count))
		return false;
	for (; count < size(); count++)
	{
		bool default_value;

		get_default(t_artifact_type(count), default_value);
		set(count, default_value);
	}
	return true;
}

VA(0x005517f0, 0x18a)
bool t_artifact_set::write(std::streambuf& stream) const
{
	put<short>(stream, k_version);
	put<unsigned short>(stream, size());

	unsigned short               byte_count = (size() + k_bits_per_byte - 1) / k_bits_per_byte;
	t_owned_array<unsigned char> buffer(new unsigned char[byte_count]);

	memset(buffer.get(), 0, byte_count);
	for (int i = 0; i < size(); i++)
	{
		if (test(i))
			buffer[i / k_bits_per_byte] |= 1 << i % k_bits_per_byte;
	}
	return ::write(stream, buffer.get(), byte_count) == byte_count;
}

VA(0x00551980, 0x207)
bool t_artifact_set::read_impl(std::streambuf& stream, int& count)
{
	short version = get<short>(stream); // Dead in retail (never read)

	unsigned short bit_count = get<unsigned short>(stream);

	if (bit_count > size())
		return false;

	unsigned short               byte_count = (bit_count + k_bits_per_byte - 1) / k_bits_per_byte;
	t_owned_array<unsigned char> buffer(new unsigned char[byte_count]);

	if (::read(stream, buffer.get(), byte_count) != byte_count)
		return false;
	for (int i = 0; i < bit_count; i++)
		set(i, (buffer[i / k_bits_per_byte] >> i % k_bits_per_byte) & 1);
	count = bit_count;
	return true;
}
