// Binary reading and writing of simple values, with exceptions for what a stream
// cannot give or take.
//
// get and put copy the bytes of a value. A string is stored with its length in front, in 16 bits.
#ifndef STREAMBUF_OPERATORS_H
#define STREAMBUF_OPERATORS_H

#include <exception>
#include <ios>
#include <streambuf>

class t_streambuf_read_failure : public std::exception
{
public:
	virtual char const* what() const;
}; // SIZE(t_streambuf_read_failure, 0xc)

class t_streambuf_write_failure : public std::exception
{
public:
	virtual char const* what() const;
}; // SIZE(t_streambuf_write_failure, 0xc)

// Both return the number of bytes that were read or written.
inline int read(std::streambuf& stream, void* data, int size)
{
	return stream.sgetn(static_cast<char*>(data), size);
}

inline int write(std::streambuf& stream, void const* data, int size)
{
	return stream.sputn(static_cast<char const*>(data), size);
}

// Evidence: the debug build has it, in resource_file_dir. That it stands in this header and says
// std::ios is seen in adventure_ai, which does not call it: std::streambuf, std::ios and the
// conversion of a std::streampos to a number are asked for there in front of std::ostream.
inline int tell(std::streambuf& stream)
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

template <class t_type>
inline void put(std::streambuf& stream, t_type const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
}

bool read_string16(std::streambuf& stream, std::string& result);

inline bool write_string16(std::streambuf& stream, std::string const& value)
{
	unsigned short length = value.length();

	return write(stream, &length, sizeof(length)) == sizeof(length)
	    && write(stream, value.data(), length) == length;
}

inline std::streambuf& operator>>(std::streambuf& stream, unsigned char& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, unsigned short& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, int& value)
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

inline std::streambuf& operator>>(std::streambuf& stream, unsigned long& value)
{
	if (read(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_read_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, unsigned char const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, unsigned short const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, int const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, unsigned int const& value)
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

inline std::streambuf& operator<<(std::streambuf& stream, unsigned long const& value)
{
	if (write(stream, &value, sizeof(value)) != sizeof(value))
		throw t_streambuf_write_failure();
	return stream;
}

#endif
