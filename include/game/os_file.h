// A file of the operating system.
#ifndef OS_FILE_H
#define OS_FILE_H

#include <stdio.h>

#include "abstract_file.h"

class t_os_file : public t_abstract_file
{
public:
	t_os_file();
	virtual ~t_os_file();

	virtual bool          open(char const* name, char const* mode);
	virtual bool          close();
	virtual long          filesize();
	virtual long          seek(long offset, int origin);
	virtual unsigned long read(void* data, unsigned long size, unsigned long count);
	virtual unsigned long write(void const* data, unsigned long size, unsigned long count);
	virtual FILE*         get_file_handle();

private:
	FILE* m_handle;
};

#endif
