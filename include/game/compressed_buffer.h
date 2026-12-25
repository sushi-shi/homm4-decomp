// A t_inflate_filter that keeps the stream it reads from alive.
#ifndef COMPRESSED_BUFFER_H
#define COMPRESSED_BUFFER_H

#include "compressed_filter.h"
#include "shared_ptr.h"

class t_compressed_buffer_base
{
public:
	t_compressed_buffer_base(t_shared_ptr<std::streambuf> stream)
		: m_stream(stream)
	{
	}
	~t_compressed_buffer_base()
	{
	}

protected:
	t_shared_ptr<std::streambuf> m_stream;
};

// The stream is a base, and the first one, so that it is there before the filter and outlives it.
class t_inflate_buffer : private t_compressed_buffer_base, public t_inflate_filter
{
public:
	t_inflate_buffer(t_shared_ptr<std::streambuf> stream)
		: t_compressed_buffer_base(stream),
		  t_inflate_filter(*stream)
	{
	}
}; // SIZE(t_inflate_buffer, 0x98)

#endif
