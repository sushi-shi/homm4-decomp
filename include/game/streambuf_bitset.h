// Binary reading and writing of bit sets. Bit 0 is the lowest bit of the first byte.
#ifndef STREAMBUF_BITSET_H
#define STREAMBUF_BITSET_H

#include <algorithm>
#include <bitset>

#include "fixed_ints.h"
#include "streambuf_operators.h"

template <size_t t_size>
inline std::bitset<t_size> get_bitset(std::streambuf& stream)
{
	i32 const k_bits_per_byte = 8;
	i32 const k_buffer_size = (t_size + k_bits_per_byte - 1) / k_bits_per_byte;

	u8 buffer[k_buffer_size];

	if (read(stream, buffer, k_buffer_size) != k_buffer_size)
		throw t_streambuf_read_failure();

	std::bitset<t_size> result;

	for (size_t i = 0; i < t_size; i++)
	{
		if (buffer[i / k_bits_per_byte] & (1 << i % k_bits_per_byte))
			result[i] = true;
	}
	return result;
}

template <size_t t_size>
inline void put_bitset(std::streambuf& stream, std::bitset<t_size> const& value)
{
	i32 const k_bits_per_byte = 8;
	i32 const k_buffer_size = (t_size + k_bits_per_byte - 1) / k_bits_per_byte;

	u8 buffer[k_buffer_size];

	std::fill_n(buffer, k_buffer_size, 0);
	for (size_t i = 0; i < t_size; i++)
	{
		if (value[i])
			buffer[i / k_bits_per_byte] |= 1 << i % k_bits_per_byte;
	}
	if (write(stream, buffer, k_buffer_size) != k_buffer_size)
		throw t_streambuf_write_failure();
}

#endif
