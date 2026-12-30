#include "precompiled.h"

#include "memory_buffer.h"

#include <algorithm>
#include <string.h>

#include "streambuf_operators.h"

static i32 const k_default_block_size = 0x10000;

t_memory_buffer::t_memory_buffer()
{
	m_block_size = k_default_block_size;
	m_put_buffer.resize(m_block_size);
	m_get_buffer.resize(m_block_size);
	reset_get_stream_ptrs(m_block_size);
	reset_put_stream_ptrs();
	m_current_block = m_blocks.begin();
	m_is_merged = false;
}

t_memory_buffer::t_memory_buffer(i32 block_size)
{
	m_block_size = block_size;
	m_put_buffer.resize(m_block_size);
	m_get_buffer.resize(m_block_size);
	reset_get_stream_ptrs(m_block_size);
	reset_put_stream_ptrs();
	m_current_block = m_blocks.begin();
	m_is_merged = false;
}

// Takes the blocks only: what the other has not flushed stays behind.
t_memory_buffer::t_memory_buffer(t_memory_buffer* other)
{
	if (other != NULL)
	{
		t_block_list::const_iterator i;

		for (i = other->m_blocks.begin(); i != other->m_blocks.end(); ++i)
			m_blocks.push_back(*i);
		m_block_size = other->m_block_size;
	}
	else
		m_block_size = k_default_block_size;
	m_put_buffer.resize(m_block_size);
	m_get_buffer.resize(m_block_size);
	reset_get_stream_ptrs(m_block_size);
	reset_put_stream_ptrs();
	m_current_block = m_blocks.begin();
	m_is_merged = false;
}

t_memory_buffer::~t_memory_buffer()
{
}

std::string t_memory_buffer::copy_buffer()
{
	t_block_list::iterator i;
	std::string            result;
	i32                    length = 0;
	i32                    put_length = pptr() - m_put_buffer.data();
	char*                  output;

	length = put_length;
	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
		length += i->size();
	result.resize(length);
	output = result.data();
	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
	{
		memcpy(output, i->data(), i->size());
		output += i->size();
	}
	memcpy(output, m_put_buffer.data(), put_length);
	return result;
}

void t_memory_buffer::flush_buffer()
{
	i32 length = pptr() - m_put_buffer.data();

	if (length == 0)
	{
		if (m_put_buffer.size() == 0)
		{
			m_put_buffer.resize(m_block_size);
			reset_put_stream_ptrs();
		}
		return;
	}
	if (length == m_block_size)
	{
		m_blocks.push_back(m_put_buffer);
		m_put_buffer = "";
		m_put_buffer.resize(m_block_size);
	}
	else
	{
		std::string block;

		block.resize(length);
		memcpy(block.data(), m_put_buffer.data(), length);
		m_blocks.push_back(block);
	}
	if (m_blocks.size() > 1)
		m_is_merged = false;
	reset_put_stream_ptrs();
}

i32 t_memory_buffer::overflow(i32 c)
{
	if (c == traits_type::eof())
		return traits_type::not_eof(c);
	flush_buffer();
	*m_put_buffer.begin() = traits_type::to_char_type(c);
	pbump(1);
	return traits_type::not_eof(c);
}

i32 t_memory_buffer::size()
{
	i32                          result = 0;
	t_block_list::const_iterator i;

	for (i = m_blocks.begin(); i != m_blocks.end(); ++i)
		result += i->size();
	result += pptr() - m_put_buffer.data();
	return result;
}

void t_memory_buffer::clear_buffer()
{
	compact();
	m_blocks.resize(0);
}

void t_memory_buffer::compact()
{
	flush_buffer();
	m_put_buffer = "";
	m_put_buffer.resize(0);
	m_get_buffer = "";
	m_get_buffer.resize(0);
	reset_get_stream_ptrs(0);
	reset_put_stream_ptrs();
}

void t_memory_buffer::merge_buffers_for_read()
{
	// Ours, not proven.
	i32 size;

	compact();
	if (m_blocks.size() == 1)
	{
		reset_for_read();
		m_is_merged = true;
		return;
	}

	std::string merged = copy_buffer();

	clear_buffer();
	m_put_buffer.empty(); // does nothing
	m_blocks.push_back(merged);
	reset_for_read();
	m_is_merged = true;
}

// Moves the reading position, and only after merge_buffers_for_read.
// Retail bug: asks for the writing mode. The callers pass both.
std::streampos t_memory_buffer::seekoff(std::streamoff offset, std::ios_base::seekdir direction,
                                        std::ios_base::openmode mode)
{
	u32 position;
	u32 size;

	if (!m_is_merged)
		return std::streamoff(-1);
	if (!(mode & std::ios_base::out))
		return std::streamoff(-1);
	size = m_get_buffer.size();
	switch (direction)
	{
	case std::ios_base::beg:
		position = offset;
		break;
	case std::ios_base::cur:
		position = gptr() - m_get_buffer.c_str() + offset;
		break;
	case std::ios_base::end:
		position = size + offset;
		break;
	}
	if (position < 0 || position > size)
		return std::streamoff(-1);
	setg(m_get_buffer.data(), m_get_buffer.data() + position, m_get_buffer.data() + m_get_buffer.size());
	return position;
}

std::streampos t_memory_buffer::seekpos(std::streampos position, std::ios_base::openmode mode)
{
	return seekoff(position, std::ios_base::beg, mode);
}

void t_memory_buffer::reset_for_read()
{
	m_current_block = m_blocks.begin();
	if (m_current_block != m_blocks.end())
	{
		reset_get_stream_ptrs(m_current_block->size());
		memcpy(m_get_buffer.data(), m_current_block->data(), m_current_block->size());
	}
	else
		reset_get_stream_ptrs(0);
}

// Never called.
void t_memory_buffer::resize_working_buffer(i32 size)
{
	m_block_size = size;
	m_put_buffer.resize(m_block_size);
	m_get_buffer.resize(m_block_size);
	reset_get_stream_ptrs(m_block_size);
	reset_put_stream_ptrs();
}

void t_memory_buffer::reset_get_stream_ptrs(i32 size)
{
	m_get_buffer.resize(size);
	setg(m_get_buffer.data(), m_get_buffer.data(), m_get_buffer.data() + m_get_buffer.size());
}

void t_memory_buffer::reset_put_stream_ptrs()
{
	setp(m_put_buffer.data(), m_put_buffer.data() + m_put_buffer.size());
}

i32 t_memory_buffer::sync()
{
	flush_buffer();
	return 0;
}

// Retail bug: whoever reads on after the end begins with the first block again, since the list is a
// ring.
i32 t_memory_buffer::underflow()
{
#if HOMM4_FIX_BUGS
	if (m_current_block == m_blocks.end())
		return traits_type::eof();
#endif
	m_current_block++;
	if (m_current_block == m_blocks.end())
		return traits_type::eof();
	reset_get_stream_ptrs(m_current_block->size());
	memcpy(m_get_buffer.data(), m_current_block->data(), m_current_block->size());
	if (egptr() > eback())
		return traits_type::to_int_type(*gptr());
	return traits_type::eof();
}

bool t_memory_buffer::read(std::streambuf& stream)
{
	u32 count;

	clear_buffer();
	count = get<u32>(stream);
	m_block_size = get<u32>(stream);
	for (u32 i = 0; i < count; i++)
	{
		i32         length = get<u32>(stream);
		std::string block;

		block.resize(length);
		stream.sgetn(block.data(), length);
		m_blocks.push_back(block);
	}
	m_put_buffer = "";
	reset_get_stream_ptrs(0);
	reset_put_stream_ptrs();
	reset_for_read();
	return true;
}

// Retail bug: a put buffer that is not compacted is written as a whole, in front of the blocks
// that were filled before it.
bool t_memory_buffer::write(std::streambuf& stream) const
{
	bool          has_put_buffer = false;
	u32 count;

	if (m_put_buffer.size() > 0)
		has_put_buffer = true;
	count = m_blocks.size();
	if (has_put_buffer == true)
		count++;
	put<u32>(stream, count);
	put<u32>(stream, m_block_size);
	if (has_put_buffer == true)
	{
		put<u32>(stream, m_put_buffer.size());
		stream.sputn(m_put_buffer.data(), m_put_buffer.size());
	}

	t_block_list::const_iterator i;

	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
	{
		put<u32>(stream, i->size());
		stream.sputn(i->data(), i->size());
	}
	return true;
}

// Never called.
void t_memory_buffer::dump_memory(std::streambuf& stream) const
{
	bool has_put_buffer = false;

	if (m_put_buffer.size() > 0)
		has_put_buffer = true;
	if (has_put_buffer == true)
		stream.sputn(m_put_buffer.data(), m_put_buffer.size());

	t_block_list::const_iterator i;

	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
		stream.sputn(i->data(), i->size());
}

// Compares the bytes; how they are cut into blocks does not matter.
bool t_memory_buffer::operator==(t_memory_buffer const& other) const
{
	char const*                  ptr = m_put_buffer.data();
	char const*                  other_ptr = other.m_put_buffer.data();
	std::string const*           block = &m_put_buffer;
	std::string const*           other_block = &other.m_put_buffer;
	t_block_list::const_iterator next = m_blocks.begin();
	t_block_list::const_iterator other_next = other.m_blocks.begin();

	while (true)
	{
		i32 length = std::min((block->data() + block->size()) - ptr, (other_block->data() + other_block->size()) - other_ptr);

		if (!std::equal(ptr, ptr + length, other_ptr))
			return false;
		ptr += length;
		other_ptr += length;

		bool at_end = false;

		if (ptr == (block->data() + block->size()))
		{
			if (next == m_blocks.end())
				at_end = true;
			else
			{
				block = &*next;
				ptr = block->data();
				++next;
			}
		}
		if (other_ptr == (other_block->data() + other_block->size()))
		{
			if (other_next == other.m_blocks.end())
				return at_end;
			other_block = &*other_next;
			other_ptr = other_block->data();
			++other_next;
		}
		if (at_end)
			return false;
	}
}

char* t_memory_buffer::get_buffer()
{
	merge_buffers_for_read();
	return m_blocks.begin()->data();
}

// Never called.
t_memory_buffer_counted::t_memory_buffer_counted()
{
}

t_memory_buffer_counted::t_memory_buffer_counted(i32 block_size)
	: t_memory_buffer(block_size)
{
}

t_memory_buffer_counted::~t_memory_buffer_counted()
{
}

t_counted_ptr<t_memory_buffer_counted> t_memory_buffer_counted::clone()
{
	t_counted_ptr<t_memory_buffer_counted> result = new t_memory_buffer_counted(m_block_size);
	t_block_list::const_iterator           i;

	flush_buffer();
	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
		result->sputn(i->data(), i->size());
	compact();
	result->compact();
	return result;
}
