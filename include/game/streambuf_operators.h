// Binary reading and writing of simple values, with exceptions for what a stream
// cannot give or take.
//
// get and put copy the bytes of a value. A string is stored with its length in front, in 16 bits.
#ifndef STREAMBUF_OPERATORS_H
#define STREAMBUF_OPERATORS_H

#include <exception>
#include <ios>
#include <streambuf>

#include "fixed_ints.h"

class t_streambuf_read_failure : public std::exception
{
public:
	virtual char const* what() const noexcept;
};

class t_streambuf_write_failure : public std::exception
{
public:
	virtual char const* what() const noexcept;
};

// Both return the number of bytes that were read or written.
inline i32 read(std::streambuf& stream, void* data, i32 size)
{
	return stream.sgetn(static_cast<char*>(data), size);
}

inline i32 write(std::streambuf& stream, void const* data, i32 size)
{
	return stream.sputn(static_cast<char const*>(data), size);
}

inline i32 tell(std::streambuf& stream)
{
	return stream.pubseekoff(0, std::ios::cur);
}

template <class t_type>
inline t_type get(std::streambuf& stream)
{
	t_type result;

	if (read(stream, &result, sizeof(result)) != sizeof(result))
		throw t_streambuf_read_failure();
	return result;
}

// A file can hold any byte where a bool stands, and every byte but 0 means true: the table of the fields of battle
// has a 36. A bool of today's compilers holds 0 or 1 and nothing else.
template <>
inline bool get<bool>(std::streambuf& stream)
{
	return get<unsigned char>(stream) != 0;
}

template <class t_type>
inline void put(std::streambuf& stream, t_type const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
}

// The build computes like the x87 of the original (-ffp-eval-method=double), and there a float expression such
// as `a * b` has the type double. put takes the type of its argument, so it would write eight bytes where the
// original wrote four, and no one would see it. A double therefore has no put without its type, and >> and <<
// have none at all: write put<float>(stream, a * b).
void            put(std::streambuf& stream, double const& value) = delete;
void            put(std::streambuf& stream, long double const& value) = delete;
std::streambuf& operator>>(std::streambuf& stream, double& value) = delete;
std::streambuf& operator<<(std::streambuf& stream, double const& value) = delete;

bool read_string16(std::streambuf& stream, std::string& result);

inline bool write_string16(std::streambuf& stream, std::string const& value)
{
	u16 length = value.length();

	return write(stream, &length, sizeof(length)) == sizeof(length)
	    && write(stream, value.data(), length) == length;
}

inline std::streambuf& operator>>(std::streambuf& stream, u8& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, u16& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, i32& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, bool& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, std::string& value)
{
	if (!read_string16(stream, value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, u32& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, u8 const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, u16 const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, i32 const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, u32 const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, bool const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, std::string const& value)
{
	if (!write_string16(stream, value))
		throw t_streambuf_write_failure();
	return stream;
}

#endif
