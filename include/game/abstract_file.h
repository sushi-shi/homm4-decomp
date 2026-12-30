// A file on the disk that is read and written like one of the C library.
#ifndef ABSTRACT_FILE_H
#define ABSTRACT_FILE_H

#include <stdio.h>
#include <string>

#include "fixed_ints.h"
#include "counted_object.h"

enum t_file_state : i32
{
	k_file_closed = 1,
	k_file_open = 2
};

class t_abstract_file : public t_counted_object
{
public:
	t_abstract_file()
		: m_state(k_file_closed)
	{
	}
	virtual ~t_abstract_file()
	{
	}

	virtual bool          open(char const* name, char const* mode) = 0;
	virtual bool          close() = 0;
	virtual i32          filesize() = 0;
	virtual i32          seek(i32 offset, i32 origin) = 0;
	virtual u32 read(void* data, u32 size, u32 count) = 0;
	virtual u32 write(void const* data, u32 size, u32 count) = 0;
	virtual FILE*         get_file_handle() = 0;

	bool is_open()
	{
		if (m_state == k_file_open)
			return true;
		return false;
	}

protected:
	t_file_state m_state;
	std::string  m_unknown_c; // Unused: most likely the name of the file
};

#endif
