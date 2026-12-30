// A stream in memory. What is written is kept in blocks of a fixed size; reading goes through the
// blocks in order. Only what has been flushed is seen by the reading side.
//
//     writer --> m_put_buffer --flush--> m_blocks:  [ 0 ] - [ 1 ] - [ 2 ] - [ 3 ]
//                                                             ^
//     reader <-- m_get_buffer <---------copy----------- m_current_block
//
// write() puts out the number of the blocks and m_block_size, and then for each block its length
// and its bytes. All these numbers have four bytes.
#ifndef MEMORY_BUFFER_H
#define MEMORY_BUFFER_H

#include <list>
#include <streambuf>
#include <string>

#include "counted_object.h"
#include "counted_ptr.h"

class t_memory_buffer : public std::streambuf
{
public:
	t_memory_buffer();
	t_memory_buffer(int block_size);
	t_memory_buffer(t_memory_buffer* other);
	virtual ~t_memory_buffer();

	void         clear_buffer();
	void         compact();                    // gives back the memory of both working buffers
	std::string  copy_buffer();
	void         dump_memory(std::streambuf& stream) const;
	char*        get_buffer();
	void         merge_buffers_for_read();
	bool         operator==(t_memory_buffer const& other) const;
	virtual bool read(std::streambuf& stream);
	void         reset_for_read();
	void         resize_working_buffer(int size);
	int          size();
	virtual bool write(std::streambuf& stream) const;

	virtual std::streampos seekoff(std::streamoff offset, std::ios_base::seekdir direction,
	                               std::ios_base::openmode mode);
	virtual std::streampos seekpos(std::streampos position, std::ios_base::openmode mode);

protected:
	typedef std::list<std::string> t_block_list;

	void        flush_buffer();
	virtual int overflow(int c);
	void        reset_get_stream_ptrs(int size);
	void        reset_put_stream_ptrs();
	virtual int sync();
	virtual int underflow();

	std::string                  m_put_buffer;
	std::string                  m_get_buffer;
	t_block_list                 m_blocks;
	int                          m_block_size;
	t_block_list::const_iterator m_current_block;    // the one in the get buffer
	bool                         m_is_merged;        // all is in one block, so that seeking works
}; // SIZE(t_memory_buffer, 0x70)

class t_memory_buffer_counted : public t_memory_buffer, public t_counted_object
{
public:
	t_memory_buffer_counted();
	t_memory_buffer_counted(int block_size);
	virtual ~t_memory_buffer_counted();

	t_counted_ptr<t_memory_buffer_counted> clone();
}; // SIZE(t_memory_buffer_counted, 0x78)

#endif
