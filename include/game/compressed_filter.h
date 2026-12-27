// Stream buffers that compress what is written to another one, and expand what is read from it. The
// compressed form is that of a .gz file.
#ifndef COMPRESSED_FILTER_H
#define COMPRESSED_FILTER_H

#include <stdexcept>
#include <streambuf>

#include "fixed_ints.h"
#include "zlib.h"

#include "compression.h"
#include "owned_ptr.h"

class t_deflate_filter : public std::streambuf
{
public:
	t_deflate_filter(std::streambuf& stream, i32 compression = k_default_compression);
	virtual ~t_deflate_filter();

	i32 close();

private:
	virtual i32 overflow(i32 c);
	virtual i32 sync();

	char* get_input_buffer()
	{
		return &m_buffer[0];
	}
	char* get_output_buffer()
	{
		return &m_buffer[k_buffer_size];
	}
	i32 overflow_compress(i32 c);
	i32 overflow_raw(i32 c);
	i32 put(u32 value);
	i32 sync_compressed();
	i32 sync_raw();

	enum
	{
		k_buffer_size = 0x2000
	};

	std::streambuf&     m_stream;
	z_stream            m_zlib;
	t_owned_array<char> m_buffer;
	u32                 m_crc;
	i32                 m_compression;
	bool                m_is_open;
};

class t_inflate_filter : public std::streambuf
{
public:
	class t_data_error : public std::runtime_error
	{
		friend class t_inflate_filter;

		t_data_error();
	};

	t_inflate_filter(std::streambuf& stream, i32 compression = k_default_compression);
	virtual ~t_inflate_filter();

	i32 close();

private:
	virtual i32 underflow();

	i32   get_char();
	char* get_input_buffer()
	{
		return &m_buffer[0];
	}
	char* get_output_buffer()
	{
		return &m_buffer[k_buffer_size];
	}
	i32 must_get_char()
	{
		i32 c = get_char();

		if (c == traits_type::eof())
			throw t_data_error();
		return c;
	}
	u32 must_get_long()
	{
		u32 result = must_get_char();

		result += must_get_char() << 8;
		result += must_get_char() << 16;
		result += must_get_char() << 24;
		return result;
	}
	void put_back_char(char c);
	i32  underflow_compress();
	i32  underflow_raw();

	enum
	{
		k_buffer_size = 0x2000
	};

	std::streambuf&     m_stream;
	z_stream            m_zlib;
	t_owned_array<char> m_buffer;
	i32                 m_unknown_78; // Unused: only the places of these two are known
	i32                 m_unknown_7c; // Unused
	u32                 m_crc;
	i32                 m_compression;
	bool                m_is_compressed;
	bool                m_at_end;
	bool                m_is_inflating;
	bool                m_is_open;
};

#endif
