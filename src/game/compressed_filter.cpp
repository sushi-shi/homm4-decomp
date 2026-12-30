#include "precompiled.h"

#include "compressed_filter.h"

#include "zutil.h"

#include "constructor_failure.h"
#include <string.h>
#include <algorithm>

// The header of a .gz file, as in gzio.c of zlib.
DATA_AT(0x00984508)
static int const gz_magic[2] = { 0x1f, 0x8b };

enum
{
	k_head_crc = 0x02,
	k_extra_field = 0x04,
	k_original_name = 0x08,
	k_comment = 0x10,
	k_reserved = 0xe0
};

// Opens a compressing stream on top of another one. With compression the buffer is split in two
// halves, pending input and deflate's output, and a ten byte .gz header goes to the stream at once
// (raw deflate, no zlib header); uncompressed, the whole buffer holds input and no header is
// written. An unknown compression value gets the default level.
VA(0x00639cc0, 0x2b8)
t_deflate_filter::t_deflate_filter(std::streambuf& stream, long compression)
	: m_stream(stream), m_buffer(new char[2 * k_buffer_size]), m_crc(crc32(0, NULL, 0)), m_is_open(false)
{
	int   level;
	int   strategy;
	char* buffer;

	m_compression = compression;
	switch (m_compression)
	{
	case k_uncompressed:
		level = Z_NO_COMPRESSION;
		strategy = Z_DEFAULT_STRATEGY;
		break;
	case k_fastest_compression:
		level = Z_BEST_SPEED;
		strategy = Z_DEFAULT_STRATEGY;
		break;
	case k_default_compression:
		level = Z_DEFAULT_COMPRESSION;
		strategy = Z_DEFAULT_STRATEGY;
		break;
	case k_best_compression:
		level = Z_BEST_COMPRESSION;
		strategy = Z_DEFAULT_STRATEGY;
		break;
	default:
		level = Z_DEFAULT_COMPRESSION;
		strategy = Z_DEFAULT_STRATEGY;
		break;
	}
	buffer = get_input_buffer();
	if (m_compression == k_uncompressed)
	{
		setg(NULL, NULL, NULL);
		setp(buffer, buffer, buffer + 2 * k_buffer_size);
	}
	else
	{
		setg(NULL, NULL, NULL);
		setp(buffer, buffer, buffer + k_buffer_size);
		m_zlib.next_in = reinterpret_cast<unsigned char*>(buffer);
		m_zlib.avail_in = 0;
		m_zlib.next_out = reinterpret_cast<unsigned char*>(get_output_buffer());
		m_zlib.avail_out = k_buffer_size;
		m_zlib.zalloc = NULL;
		m_zlib.zfree = NULL;

		int result = deflateInit2(&m_zlib, level, Z_DEFLATED, -MAX_WBITS, DEF_MEM_LEVEL, strategy);

		if (result != Z_OK)
			throw t_constructor_failure<t_deflate_filter>();

		char header[10];

		std::fill_n(header, sizeof(header), '\0');
		header[0] = gz_magic[0];
		header[1] = gz_magic[1];
		header[2] = Z_DEFLATED;
		header[9] = OS_CODE;
		if (m_stream.sputn(header, sizeof(header)) < sizeof(header))
			throw t_constructor_failure<t_deflate_filter>();
	}
	m_is_open = true;
}

VA(0x0063a100, 0xaf)
t_deflate_filter::~t_deflate_filter()
{
	try
	{
		close();
	}
	catch (...)
	{
	}
}

// Gives 0, or EOF after an error, as fclose does.
VA(0x0063a1b0, 0x380)
int t_deflate_filter::close()
{
	if (!m_is_open)
		return 0;
	m_is_open = false;
	if (m_compression == k_uncompressed)
	{
		char* buffer = get_input_buffer();
		int   count = pptr() - pbase();

		if (m_stream.sputn(buffer, count) < count)
			return EOF;
	}
	else
	{
		char* input = get_input_buffer();
		char* output = get_output_buffer();
		int   result;

		assert(pptr() >= input && pptr() <= input + k_buffer_size);
		m_zlib.next_in = reinterpret_cast<unsigned char*>(input);
		m_zlib.avail_in = pptr() - input;
		m_crc = crc32(m_crc, m_zlib.next_in, m_zlib.avail_in);
		while ((result = deflate(&m_zlib, Z_FINISH)) == Z_OK || result == Z_BUF_ERROR)
		{
			assert(m_zlib.avail_out >= 0 && m_zlib.avail_out <= k_buffer_size);
			if (m_stream.sputn(output, k_buffer_size - m_zlib.avail_out) < k_buffer_size - m_zlib.avail_out)
				return EOF;
			m_zlib.next_out = reinterpret_cast<unsigned char*>(output);
			m_zlib.avail_out = k_buffer_size;
		}
		assert(result == Z_STREAM_END);
		if (m_stream.sputn(output, k_buffer_size - m_zlib.avail_out) < k_buffer_size - m_zlib.avail_out)
			return EOF;
		if (put(m_crc) == EOF || put(m_zlib.total_in) == EOF)
			return EOF;
		result = deflateEnd(&m_zlib);
		if (result != Z_OK)
			return EOF;
	}
	return 0;
}

// The lowest byte first.
int t_deflate_filter::put(unsigned long value)
{
	if (m_stream.sputc(value & 0xff) == traits_type::eof())
		return EOF;
	if (m_stream.sputc((value >> 8) & 0xff) == traits_type::eof())
		return EOF;
	if (m_stream.sputc((value >> 16) & 0xff) == traits_type::eof())
		return EOF;
	if (m_stream.sputc((value >> 24) & 0xff) == traits_type::eof())
		return EOF;
	return 0;
}

VA(0x0063a530, 0x64)
int t_deflate_filter::sync()
{
	if (m_compression == k_uncompressed)
		return sync_raw();
	return sync_compressed();
}

int t_deflate_filter::sync_raw()
{
	char* buffer = get_input_buffer();
	int   count = pptr() - pbase();

	if (m_stream.sputn(buffer, count) < count)
		return -1;
	if (m_stream.pubsync() == -1)
		return -1;
	setp(buffer, buffer, buffer + 2 * k_buffer_size);
	return 0;
}

VA(0x0063a5a0, 0xe1)
int t_deflate_filter::sync_compressed()
{
	char* input = get_input_buffer();
	char* output = get_output_buffer();
	// Dead in retail (never read): an error of zlib is not noticed
	int   result;

	assert(pptr() >= input && pptr() <= input + k_buffer_size);
	m_zlib.next_in = reinterpret_cast<unsigned char*>(input);
	m_zlib.avail_in = pptr() - input;
	m_crc = crc32(m_crc, m_zlib.next_in, m_zlib.avail_in);
	while (result = deflate(&m_zlib, Z_SYNC_FLUSH), m_zlib.avail_in > 0)
	{
		assert(m_zlib.avail_out >= 0 && m_zlib.avail_out <= k_buffer_size);
		if (m_stream.sputn(output, k_buffer_size - m_zlib.avail_out) < k_buffer_size - m_zlib.avail_out)
			return -1;
		m_zlib.next_out = reinterpret_cast<unsigned char*>(output);
		m_zlib.avail_out = k_buffer_size;
	}
	assert(m_zlib.avail_out >= 0 && m_zlib.avail_out <= k_buffer_size);
	if (m_stream.sputn(output, k_buffer_size - m_zlib.avail_out) < k_buffer_size - m_zlib.avail_out)
		return -1;
	m_zlib.next_out = reinterpret_cast<unsigned char*>(output);
	m_zlib.avail_out = k_buffer_size;
	if (m_stream.pubsync() == -1)
		return -1;
	setp(input, input, input + k_buffer_size);
	return 0;
}

VA(0x0063a690, 0x76)
int t_deflate_filter::overflow(int c)
{
	if (c != traits_type::eof())
	{
		if (m_compression == k_uncompressed)
			return overflow_raw(c);
		return overflow_compress(c);
	}
	return traits_type::not_eof(c);
}

int t_deflate_filter::overflow_raw(int c)
{
	char* buffer = get_input_buffer();

	if (c != traits_type::eof())
	{
		if (m_stream.sputn(buffer, 2 * k_buffer_size) < 2 * k_buffer_size)
			return traits_type::eof();
		setp(buffer, buffer, buffer + 2 * k_buffer_size);
		*buffer = traits_type::to_char_type(c);
		pbump(1);
	}
	return traits_type::not_eof(c);
}

VA(0x0063a710, 0xbc)
int t_deflate_filter::overflow_compress(int c)
{
	char* input = get_input_buffer();
	char* output = get_output_buffer();
	// Dead in retail (never read): only the assertion of the debug build looks at it, so an
	// error of zlib is not noticed
	int   result;

	assert(pptr() >= input && pptr() <= input + k_buffer_size);
	m_zlib.next_in = reinterpret_cast<unsigned char*>(input);
	m_zlib.avail_in = pptr() - input;
	m_crc = crc32(m_crc, m_zlib.next_in, m_zlib.avail_in);
	while (result = deflate(&m_zlib, Z_NO_FLUSH), m_zlib.avail_in > 0)
	{
		assert(m_zlib.avail_out >= 0 && m_zlib.avail_out <= k_buffer_size);
		if (m_stream.sputn(output, k_buffer_size - m_zlib.avail_out) < k_buffer_size - m_zlib.avail_out)
			return traits_type::eof();
		m_zlib.next_out = reinterpret_cast<unsigned char*>(output);
		m_zlib.avail_out = k_buffer_size;
	}
	// Evidence: in the debug build the length of the condition, and the register behind it, fit
	// three comparisons of which one reads a member and two a local; the words are ours.
	assert(m_zlib.avail_in == 0 && (result == Z_OK || result == Z_BUF_ERROR));
	setp(input, input, input + k_buffer_size);
	*input = traits_type::to_char_type(c);
	pbump(1);
	return traits_type::not_eof(c);
}

VA(0x0063a7d0, 0x108)
t_inflate_filter::t_data_error::t_data_error()
	: std::runtime_error("")
{
}

VA(0x0063a900, 0x6d)
int t_inflate_filter::get_char()
{
	if (m_zlib.avail_in == 0)
	{
		if (m_at_end)
			return traits_type::eof();

		int count = m_stream.sgetn(get_input_buffer(), k_buffer_size);

		if (count < k_buffer_size)
			m_at_end = true;
		m_zlib.next_in = reinterpret_cast<unsigned char*>(get_input_buffer());
		m_zlib.avail_in = count;
		if (m_zlib.avail_in == 0)
			return traits_type::eof();
	}

	int result = traits_type::to_int_type(*m_zlib.next_in++);

	--m_zlib.avail_in;
	return result;
}

void t_inflate_filter::put_back_char(char c)
{
	assert(reinterpret_cast<char*>(m_zlib.next_in) > get_input_buffer());
	assert(static_cast<char>(m_zlib.next_in[-1]) == c);
	--m_zlib.next_in;
	++m_zlib.avail_in;
}

// A stream without the two bytes of a .gz file is read as it is.
//
//     0       2         3       4              10
//     +-------+---------+-------+--------------+-------------+------+----------+--------+
//     | 1f 8b | deflate | flags | time, system | extra parts | data | checksum | length |
//     +-------+---------+-------+--------------+-------------+------+----------+--------+
//                                                                     4          4
//
// The extra parts come in this order, each only with its flag, and are passed over: two bytes and
// as many as they say (k_extra_field), a name and a comment, each up to a 0, and a checksum of two
// bytes. The files that the game writes have none of them.
VA(0x0063a970, 0x622)
t_inflate_filter::t_inflate_filter(std::streambuf& stream, long compression)
	: m_stream(stream), m_buffer(new char[2 * k_buffer_size]), m_crc(crc32(0, NULL, 0)), m_compression(compression),
	  m_is_compressed(true), m_at_end(false), m_is_inflating(false), m_is_open(false)
{
	if (m_compression == k_uncompressed)
	{
		char* buffer = get_input_buffer();

		setg(buffer, buffer, buffer);
		setp(NULL, NULL, NULL);
	}
	else
	{
		char* output = get_output_buffer();

		setg(output, output, output);
		setp(NULL, NULL, NULL);
		m_zlib.next_in = reinterpret_cast<unsigned char*>(get_input_buffer());
		m_zlib.avail_in = 0;
		m_zlib.next_out = reinterpret_cast<unsigned char*>(output);
		m_zlib.avail_out = k_buffer_size;
		m_zlib.zalloc = NULL;
		m_zlib.zfree = NULL;
		try
		{
			int first = get_char();

			if (first == traits_type::eof())
				throw false;
			try
			{
				if (first != gz_magic[0])
					throw false;

				int second = get_char();

				if (second == traits_type::eof())
					throw false;
				if (second != gz_magic[1])
				{
					put_back_char(second);
					throw false;
				}
			}
			catch (bool)
			{
				put_back_char(first);
				throw;
			}
		}
		catch (bool)
		{
			m_is_compressed = false;
		}
		if (m_is_compressed)
		{
			if (must_get_char() != Z_DEFLATED)
				throw t_data_error();

			int flags = must_get_char();

			if ((flags & k_reserved) != 0)
				throw t_data_error();
			for (int i = 6; i > 0; --i) // time, flags and system
				must_get_char();
			if ((flags & k_extra_field) != 0)
			{
				unsigned int length = must_get_char();

				length += must_get_char() << 8;
				while (length-- > 0)
					must_get_char();
			}
			if ((flags & k_original_name) != 0)
			{
				while (must_get_char() != 0)
					;
			}
			if ((flags & k_comment) != 0)
			{
				while (must_get_char() != 0)
					;
			}
			if ((flags & k_head_crc) != 0)
			{
				must_get_char();
				must_get_char();
			}

			int result = inflateInit2(&m_zlib, -MAX_WBITS);

			if (result != Z_OK)
				throw t_data_error();
			m_is_inflating = true;
		}
	}
	m_is_open = true;
}

VA(0x0063b130, 0xaf)
t_inflate_filter::~t_inflate_filter()
{
	try
	{
		close();
	}
	catch (...)
	{
	}
}

// Gives back what was read from the other stream and not used. When the compressed data has been
// read to its end, nothing is given back: what follows it in the buffer is lost.
VA(0x0063b1e0, 0xc7)
int t_inflate_filter::close()
{
	if (!m_is_open)
		return 0;
	m_is_open = false;
	if (m_compression == k_uncompressed)
	{
		if (egptr() > gptr())
			m_stream.pubseekoff(gptr() - egptr(), std::ios_base::cur, std::ios_base::in);
	}
	else
	{
		if (m_zlib.avail_in > 0)
			m_stream.pubseekoff(-static_cast<int>(m_zlib.avail_in), std::ios_base::cur, std::ios_base::in);
		if (m_is_compressed)
		{
			if (m_is_inflating)
			{
				int result = inflateEnd(&m_zlib);

				if (result != Z_OK)
					return EOF;
			}
		}
		else
		{
			if (egptr() > gptr())
				m_stream.pubseekoff(gptr() - egptr(), std::ios_base::cur, std::ios_base::in);
		}
	}
	return 0;
}

VA(0x0063b2b0, 0x65)
int t_inflate_filter::underflow()
{
	if (m_compression == k_uncompressed)
		return underflow_raw();
	return underflow_compress();
}

int t_inflate_filter::underflow_raw()
{
	char* buffer = get_input_buffer();
	int   count = m_stream.sgetn(buffer, 2 * k_buffer_size);

	if (count < 2 * k_buffer_size)
		m_at_end = true;
	setg(buffer, buffer, buffer + count);
	if (egptr() > eback())
		return traits_type::to_int_type(*gptr());
	return traits_type::eof();
}

// The checksum and the size at the end are read, but nothing compares them. The checksum that is
// counted here would often be wrong too: if a buffer of input does not fill the output, the next
// round counts the same bytes once more.
VA(0x0063b320, 0x253)
int t_inflate_filter::underflow_compress()
{
	char* input = get_input_buffer();
	char* output = get_output_buffer();

	assert(gptr() == egptr());
	assert(reinterpret_cast<char*>(m_zlib.next_out) == output);
	assert(m_zlib.avail_out == k_buffer_size);
	while (m_zlib.avail_out > 0 && (m_zlib.avail_in > 0 || !m_at_end))
	{
		if (m_zlib.avail_in == 0)
		{
			int count = m_stream.sgetn(input, k_buffer_size);

			if (count < k_buffer_size)
				m_at_end = true;
			m_zlib.next_in = reinterpret_cast<unsigned char*>(input);
			m_zlib.avail_in = count;
		}
		if (m_zlib.avail_in > 0)
		{
			if (m_is_compressed)
			{
				if (m_is_inflating)
				{
					int result = inflate(&m_zlib, Z_SYNC_FLUSH);

					switch (result)
					{
					case Z_DATA_ERROR:
						throw t_data_error();
					}
					m_crc = crc32(m_crc, m_zlib.next_out - (k_buffer_size - m_zlib.avail_out),
					              k_buffer_size - m_zlib.avail_out);
					if (result == Z_STREAM_END)
					{
						result = inflateEnd(&m_zlib);
						assert(result == Z_OK);
						m_is_inflating = false;
						must_get_long();
						must_get_long();
						m_zlib.avail_in = 0;
						m_at_end = true;
						break;
					}
					// Evidence: the debug build has no `else` in front of an assertion here; the
					// condition, which compares a local, is our reading.
					assert(result == Z_OK);
				}
			}
			else
			{
				unsigned int count = m_zlib.avail_in < m_zlib.avail_out ? m_zlib.avail_in : m_zlib.avail_out;

				memcpy(m_zlib.next_out, m_zlib.next_in, count);
				m_zlib.next_in += count;
				m_zlib.avail_in -= count;
				m_zlib.next_out += count;
				m_zlib.avail_out -= count;
			}
		}
	}
	setg(output, output, output - m_zlib.avail_out + k_buffer_size);
	m_zlib.next_out = reinterpret_cast<unsigned char*>(output);
	m_zlib.avail_out = k_buffer_size;
	return egptr() > eback() ? traits_type::to_int_type(*gptr()) : traits_type::eof();
}
