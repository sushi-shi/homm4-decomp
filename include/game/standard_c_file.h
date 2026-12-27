// A file of the C library.
#ifndef STANDARD_C_FILE_H
#define STANDARD_C_FILE_H

#include <stdio.h>

#include "fixed_ints.h"
#include "abstract_file.h"

class t_standard_c_file : public t_abstract_file
{
public:
	t_standard_c_file();
	virtual ~t_standard_c_file();

	virtual bool          open(char const* name, char const* mode);
	virtual bool          close();
	virtual i32           filesize();
	virtual i32           seek(i32 offset, i32 origin);
	virtual u32           read(void* data, u32 size, u32 count);
	virtual u32           write(void const* data, u32 size, u32 count);
	virtual FILE*         get_file_handle();

private:
	FILE* m_file;
};

#endif
