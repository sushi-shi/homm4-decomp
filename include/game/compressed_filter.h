// Stream buffers that compress what is written to another one, and expand what is read from it. The compressed
// form is that of a .gz file.
#ifndef COMPRESSED_FILTER_H
#define COMPRESSED_FILTER_H

#include <stdexcept>
#include <streambuf>

// The library is compiled with /Gr.
#define ZEXPORT __fastcall
#include "zlib.h"

#include "owned_array.h"

enum
{
	k_uncompressed = 1,              // the bytes as they are, without header and trailer
	k_fastest_compression = 2,
	k_default_compression = 3,
	k_best_compression = 4
};

class t_deflate_filter : public std::streambuf
{
public:
	t_deflate_filter(std::streambuf& stream, long compression = k_default_compression);
	virtual ~t_deflate_filter();

	int close();

private:
	virtual int overflow(int c);
	virtual int sync();

	char* get_input_buffer()
	{
		return &m_buffer[0];
	}
	char* get_output_buffer()
	{
		return &m_buffer[k_buffer_size];
	}
	int overflow_compress(int c);
	int overflow_raw(int c);
	int put(unsigned long value);
	int sync_compressed();
	int sync_raw();

	enum
	{
		k_buffer_size = 0x2000
	};

	std::streambuf&     m_stream;
	z_stream            m_zlib;
	t_owned_array<char> m_buffer;
	unsigned long       m_crc;
	long                m_compression;
	bool                m_is_open;
};

class t_inflate_filter : public std::streambuf
{
public:
	// Evidence: of the copy constructor, 0x0063afa0, only the end differs: heroes4.exe repeats the epilogue where
	// ours jumps to it. The equal copy constructor of t_constructor_failure jumps in both.
	class t_data_error : public std::runtime_error
	{
		friend class t_inflate_filter;

		t_data_error();
	};

	t_inflate_filter(std::streambuf& stream, long compression = k_default_compression);
	virtual ~t_inflate_filter();

	int close();

private:
	virtual int underflow();

	int   get_char();
	char* get_input_buffer()
	{
		return &m_buffer[0];
	}
	char* get_output_buffer()
	{
		return &m_buffer[k_buffer_size];
	}
	int must_get_char()
	{
		int c = get_char();

		if (c == traits_type::eof())
			throw t_data_error();
		return c;
	}
	unsigned long must_get_long()
	{
		unsigned long result = must_get_char();

		result += must_get_char() << 8;
		result += must_get_char() << 16;
		result += must_get_char() << 24;
		return result;
	}
	void put_back_char(char c);
	int  underflow_compress();
	int  underflow_raw();

	enum
	{
		k_buffer_size = 0x2000
	};

	std::streambuf&     m_stream;
	z_stream            m_zlib;
	t_owned_array<char> m_buffer;
	int                 m_unknown_78;                // neither of the two is ever used
	int                 m_unknown_7c;
	unsigned long       m_crc;
	long                m_compression;
	bool                m_is_compressed;
	bool                m_at_end;
	bool                m_is_inflating;
	bool                m_is_open;
};

#endif
