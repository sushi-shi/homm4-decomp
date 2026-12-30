#include "precompiled.h"

#include "memory_buffer.h"

#include <algorithm>
#include <string.h>

#include "streambuf_operators.h"

static int const k_default_block_size = 0x10000;

VA(0x00792130, 0x211)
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

VA(0x00792370, 0x215)
t_memory_buffer::t_memory_buffer(int block_size)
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
VA(0x00792590, 0x283)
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

VA(0x00792820, 0x120)
t_memory_buffer::~t_memory_buffer()
{
}

VA(0x00792940, 0x1b7)
std::string t_memory_buffer::copy_buffer()
{
	t_block_list::iterator i;
	std::string            result;
	int                    length = 0;
	int                    put_length = pptr() - m_put_buffer.begin();
	char*                  output;

	length = put_length;
	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
		length += i->size();
	result.resize(length);
	output = result.begin();
	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
	{
		memcpy(output, i->begin(), i->size());
		output += i->size();
	}
	memcpy(output, m_put_buffer.begin(), put_length);
	return result;
}

VA(0x00792b00, 0x272)
void t_memory_buffer::flush_buffer()
{
	int length = pptr() - m_put_buffer.begin();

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
		memcpy(block.begin(), m_put_buffer.begin(), length);
		m_blocks.push_back(block);
	}
	if (m_blocks.size() > 1)
		m_is_merged = false;
	reset_put_stream_ptrs();
}

VA(0x00792d80, 0x66)
int t_memory_buffer::overflow(int c)
{
	if (c == traits_type::eof())
		return traits_type::not_eof(c);
	flush_buffer();
	*m_put_buffer.begin() = traits_type::to_char_type(c);
	pbump(1);
	return traits_type::not_eof(c);
}

VA(0x00792df0, 0xa6)
int t_memory_buffer::size()
{
	int                          result = 0;
	t_block_list::const_iterator i;

	for (i = m_blocks.begin(); i != m_blocks.end(); ++i)
		result += i->size();
	result += pptr() - m_put_buffer.begin();
	return result;
}

VA(0x00792ea0, 0x152)
void t_memory_buffer::clear_buffer()
{
	compact();
	m_blocks.resize(0);
}

VA(0x00793000, 0x14e)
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

// Evidence: both the debug build and the inlining in heroes4.exe have a call here that takes
// no argument, has no effect and belongs to a string member. empty() is the likely one, for
// either of the two buffers.
VA(0x00793150, 0x23e)
void t_memory_buffer::merge_buffers_for_read()
{
	// Chosen for the match, not proven: the debug build has 4 bytes here that nothing
	// reads; the name is ours.
	int size;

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
VA(0x00793390, 0x13f)
std::streampos t_memory_buffer::seekoff(std::streamoff offset, std::ios_base::seekdir direction,
                                        std::ios_base::openmode mode)
{
	unsigned int position;
	unsigned int size;

	if (!m_is_merged)
		return std::_BADOFF;
	if (!(mode & std::ios_base::out))
		return std::_BADOFF;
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
		return std::_BADOFF;
	setg(m_get_buffer.begin(), m_get_buffer.begin() + position, m_get_buffer.end());
	return position;
}

VA(0x007934d0, 0x23)
std::streampos t_memory_buffer::seekpos(std::streampos position, std::ios_base::openmode mode)
{
	return seekoff(position, std::ios_base::beg, mode);
}

VA(0x00793500, 0x17e)
void t_memory_buffer::reset_for_read()
{
	m_current_block = m_blocks.begin();
	if (m_current_block != m_blocks.end())
	{
		reset_get_stream_ptrs(m_current_block->size());
		memcpy(m_get_buffer.begin(), m_current_block->begin(), m_current_block->size());
	}
	else
		reset_get_stream_ptrs(0);
}

// Dead in retail (never called).
void t_memory_buffer::resize_working_buffer(int size)
{
	m_block_size = size;
	m_put_buffer.resize(m_block_size);
	m_get_buffer.resize(m_block_size);
	reset_get_stream_ptrs(m_block_size);
	reset_put_stream_ptrs();
}

VA(0x00793680, 0x126)
void t_memory_buffer::reset_get_stream_ptrs(int size)
{
	m_get_buffer.resize(size);
	setg(m_get_buffer.begin(), m_get_buffer.begin(), m_get_buffer.end());
}

VA(0x007937b0, 0xb2)
void t_memory_buffer::reset_put_stream_ptrs()
{
	setp(m_put_buffer.begin(), m_put_buffer.begin(), m_put_buffer.end());
}

VA(0x00793870, 0x8)
int t_memory_buffer::sync()
{
	flush_buffer();
	return 0;
}

// Retail bug: whoever reads on after the end begins with the first block again, since the list is a
// ring.
VA(0x00793880, 0xd3)
int t_memory_buffer::underflow()
{
	m_current_block++;
	if (m_current_block == m_blocks.end())
		return traits_type::eof();
	reset_get_stream_ptrs(m_current_block->size());
	memcpy(m_get_buffer.begin(), m_current_block->begin(), m_current_block->size());
	if (egptr() > eback())
		return traits_type::to_int_type(*gptr());
	return traits_type::eof();
}

VA(0x00793960, 0x278)
bool t_memory_buffer::read(std::streambuf& stream)
{
	unsigned long count;

	clear_buffer();
	count = get<unsigned long>(stream);
	m_block_size = get<unsigned long>(stream);
	for (unsigned int i = 0; i < count; i++)
	{
		int         length = get<unsigned long>(stream);
		std::string block;

		block.resize(length);
		stream.sgetn(block.begin(), length);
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
VA(0x00793be0, 0x12b)
bool t_memory_buffer::write(std::streambuf& stream) const
{
	bool          has_put_buffer = false;
	unsigned long count;

	if (m_put_buffer.size() > 0)
		has_put_buffer = true;
	count = m_blocks.size();
	if (has_put_buffer == true)
		count++;
	put<unsigned long>(stream, count);
	put<unsigned long>(stream, m_block_size);
	if (has_put_buffer == true)
	{
		put<unsigned long>(stream, m_put_buffer.size());
		stream.sputn(m_put_buffer.begin(), m_put_buffer.size());
	}

	t_block_list::const_iterator i;

	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
	{
		put<unsigned long>(stream, i->size());
		stream.sputn(i->begin(), i->size());
	}
	return true;
}

// Dead in retail (never called).
void t_memory_buffer::dump_memory(std::streambuf& stream) const
{
	bool has_put_buffer = false;

	if (m_put_buffer.size() > 0)
		has_put_buffer = true;
	if (has_put_buffer == true)
		stream.sputn(m_put_buffer.begin(), m_put_buffer.size());

	t_block_list::const_iterator i;

	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
		stream.sputn(i->begin(), i->size());
}

// Compares the bytes; how they are cut into blocks does not matter.
VA(0x00793d10, 0x130)
bool t_memory_buffer::operator==(t_memory_buffer const& other) const
{
	char const*                  ptr = m_put_buffer.begin();
	char const*                  other_ptr = other.m_put_buffer.begin();
	std::string const*           block = &m_put_buffer;
	std::string const*           other_block = &other.m_put_buffer;
	t_block_list::const_iterator next = m_blocks.begin();
	t_block_list::const_iterator other_next = other.m_blocks.begin();

	while (true)
	{
		int length = std::_cpp_min(block->end() - ptr, other_block->end() - other_ptr);

		if (!std::equal(ptr, ptr + length, other_ptr))
			return false;
		ptr += length;
		other_ptr += length;

		bool at_end = false;

		if (ptr == block->end())
		{
			if (next == m_blocks.end())
				at_end = true;
			else
			{
				block = &*next;
				ptr = block->begin();
				++next;
			}
		}
		if (other_ptr == other_block->end())
		{
			if (other_next == other.m_blocks.end())
				return at_end;
			other_block = &*other_next;
			other_ptr = other_block->begin();
			++other_next;
		}
		if (at_end)
			return false;
	}
}

VA(0x00793e40, 0x87)
char* t_memory_buffer::get_buffer()
{
	merge_buffers_for_read();
	return m_blocks.begin()->begin();
}

// Dead in retail (never called).
t_memory_buffer_counted::t_memory_buffer_counted()
{
}

VA(0x00793ef0, 0x2e)
t_memory_buffer_counted::t_memory_buffer_counted(int block_size)
	: t_memory_buffer(block_size)
{
}

VA(0x00793f20, 0x151)
t_memory_buffer_counted::~t_memory_buffer_counted()
{
}

VA(0x00794080, 0x1e7)
t_counted_ptr<t_memory_buffer_counted> t_memory_buffer_counted::clone()
{
	t_counted_ptr<t_memory_buffer_counted> result = new t_memory_buffer_counted(m_block_size);
	t_block_list::const_iterator           i;

	flush_buffer();
	for (i = m_blocks.begin(); i != m_blocks.end(); i++)
		result->sputn(i->begin(), i->size());
	compact();
	result->compact();
	return result;
}
