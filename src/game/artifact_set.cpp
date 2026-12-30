#include "precompiled.h"

#include "artifact_set.h"

#include <string.h>

#include "owned_ptr.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = 0;
	i32 const k_bits_per_byte = 8;
}

bool t_artifact_set::read(std::streambuf& stream, bool default_value)
{
	i32 count;

	if (!read_impl(stream, count))
		return false;
	for (; count < size(); count++)
		set(count, default_value);
	return true;
}

bool t_artifact_set::read(std::streambuf& stream, t_handler_2<t_artifact_type, bool&> get_default)
{
	i32 count;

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

bool t_artifact_set::write(std::streambuf& stream) const
{
	put<i16>(stream, k_version);
	put<u16>(stream, size());

	u16               byte_count = (size() + k_bits_per_byte - 1) / k_bits_per_byte;
	t_owned_array<u8> buffer(new u8[byte_count]);

	memset(buffer.get(), 0, byte_count);
	for (i32 i = 0; i < size(); i++)
	{
		if (test(i))
			buffer[i / k_bits_per_byte] |= 1 << i % k_bits_per_byte;
	}
	return ::write(stream, buffer.get(), byte_count) == byte_count;
}

bool t_artifact_set::read_impl(std::streambuf& stream, i32& count)
{
	i16 version = get<i16>(stream); // Never read

	u16 bit_count = get<u16>(stream);

	if (bit_count > size())
		return false;

	u16               byte_count = (bit_count + k_bits_per_byte - 1) / k_bits_per_byte;
	t_owned_array<u8> buffer(new u8[byte_count]);

	if (::read(stream, buffer.get(), byte_count) != byte_count)
		return false;
	for (i32 i = 0; i < bit_count; i++)
		set(i, (buffer[i / k_bits_per_byte] >> i % k_bits_per_byte) & 1);
	count = bit_count;
	return true;
}
