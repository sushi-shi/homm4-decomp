#include "precompiled.h"

#include "os_file.h"

#include <string.h>

#include <assert.h>

#include "platform/file.h"

t_os_file::t_os_file()
{
	m_state = k_file_closed;
	m_handle = 0;
}

t_os_file::~t_os_file()
{
	close();
}

// The original opens the file with Windows' own call: for reading with "r", for writing alone with "w", and only
// "w+" makes a file that is not there; none of them empties one.
//
// Retail bug: a mode without "r" and "w" opens the file with whatever `access` happens to hold. Here it is opened
// for reading.
bool t_os_file::open(char const* name, char const* mode)
{
	FILE* handle;

	close();
	assert(name != NULL && mode != NULL);
	if (strstr(mode, "w"))
	{
		handle = platform::open_file(name, "r+b");
		if (handle == 0 && strstr(mode, "w+"))
			handle = platform::open_file(name, "w+b");
	}
	else
		handle = platform::open_file(name, "rb");
	if (handle == 0)
		return false;
	m_state = k_file_open;
	m_handle = handle;
	return true;
}

bool t_os_file::close()
{
	FILE* handle = m_handle;

	if (m_state == k_file_open)
	{
		if (fclose(handle) != 0)
			return false;
	}
	m_state = k_file_closed;
	m_handle = 0;
	return true;
}

// The game also asks a file that could not be opened, as the first of its archives, which only a patch brings.
// Windows answers such a handle with a failure, and so do these four.
i32 t_os_file::filesize()
{
	FILE* handle = m_handle;

	if (handle == 0)
		return -1;

	i32 position = ftell(handle);
	i32 result;

	if (fseek(handle, 0, SEEK_END) != 0)
		return -1;
	result = ftell(handle);
	fseek(handle, position, SEEK_SET);
	return result;
}

// As fseek: 0 when it succeeds. Any other origin than the three gives -1.
i32 t_os_file::seek(i32 offset, i32 origin)
{
	FILE* handle = m_handle;

	switch (origin)
	{
	case SEEK_SET:
	case SEEK_CUR:
	case SEEK_END:
		break;
	default:
		return -1;
	}
	if (handle == 0 || fseek(handle, offset, origin) != 0)
		return 1;
	return 0;
}

// Unlike fread both return the number of bytes, not of items.
u32 t_os_file::read(void* data, u32 size, u32 count)
{
	FILE* handle = m_handle;

	if (handle == 0)
		return NULL;
	return fread(data, 1, size * count, handle);
}

u32 t_os_file::write(void const* data, u32 size, u32 count)
{
	FILE* handle = m_handle;

	if (handle == 0)
		return NULL;
	return fwrite(data, 1, size * count, handle);
}

FILE* t_os_file::get_file_handle()
{
	return m_handle;
}
