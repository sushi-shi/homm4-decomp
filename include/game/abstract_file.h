// A file on the disk that is read and written like one of the C library.
#ifndef ABSTRACT_FILE_H
#define ABSTRACT_FILE_H

#include <string>

#include "counted_object.h"

enum t_file_state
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
	virtual long          filesize() = 0;
	virtual long          seek(long offset, int origin) = 0;
	virtual unsigned long read(void* data, unsigned long size, unsigned long count) = 0;
	virtual unsigned long write(void const* data, unsigned long size, unsigned long count) = 0;
	virtual char*         get_file_handle() = 0;

	bool is_open()
	{
		if (m_state == k_file_open)
			return true;
		return false;
	}

protected:
	t_file_state m_state;
	std::string  m_unknown_c; // Dead in retail (never used): most likely the name of the file
}; // SIZE(t_abstract_file, 0x1c)

#endif
