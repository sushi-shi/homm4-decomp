// A file of the C library.
#ifndef STANDARD_C_FILE_H
#define STANDARD_C_FILE_H

#include <stdio.h>

#include "abstract_file.h"

class t_standard_c_file : public t_abstract_file
{
public:
	t_standard_c_file();
	virtual ~t_standard_c_file();

	virtual bool          open(char const* name, char const* mode);
	virtual bool          close();
	virtual long          filesize();
	virtual long          seek(long offset, int origin);
	virtual unsigned long read(void* data, unsigned long size, unsigned long count);
	virtual unsigned long write(void const* data, unsigned long size, unsigned long count);
	virtual char*         get_file_handle();

private:
	FILE* m_file;
}; // SIZE(t_standard_c_file, 0x20)

#endif
