#include "precompiled.h"

#include "os_file.h"

#include <string.h>

#include <assert.h>

VA(0x007cc060, 0x2e)
t_os_file::t_os_file()
{
	m_state = k_file_closed;
	m_handle = INVALID_HANDLE_VALUE;
}

VA(0x007cc0b0, 0x74)
t_os_file::~t_os_file()
{
	close();
}

// Retail bug: a mode without "r" and "w" opens the file with whatever `access` happens to hold.
VA(0x007cc1a0, 0xb3)
bool t_os_file::open(char const* name, char const* mode)
{
	LPCTSTR             file_name;
	DWORD               access;
	DWORD               share_mode;
	SECURITY_ATTRIBUTES attributes;
	DWORD               creation;
	DWORD               flags;
	HANDLE              template_file;
	HANDLE              handle;

	close();
	file_name = name;
	assert(name != NULL && mode != NULL);
	if (strstr(mode, "r"))
		access = GENERIC_READ;
	if (strstr(mode, "w"))
		access = GENERIC_WRITE;
	share_mode = FILE_SHARE_READ | FILE_SHARE_WRITE;
	attributes.bInheritHandle = FALSE;
	attributes.lpSecurityDescriptor = NULL;
	attributes.nLength = sizeof(attributes);
	if (strstr(mode, "w+"))
		creation = OPEN_ALWAYS;
	else
		creation = OPEN_EXISTING;
	flags = FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS;
	template_file = NULL;
	handle = CreateFile(file_name, access, share_mode, &attributes, creation, flags, template_file);
	if (handle == INVALID_HANDLE_VALUE)
		return false;
	m_state = k_file_open;
	m_handle = handle;
	return true;
}

VA(0x007cc260, 0x2e)
bool t_os_file::close()
{
	HANDLE handle = m_handle;

	if (m_state == k_file_open)
	{
		BOOL result = CloseHandle(handle);

		if (!result)
			return false;
	}
	m_state = k_file_closed;
	m_handle = INVALID_HANDLE_VALUE;
	return true;
}

VA(0x007cc290, 0x14)
long t_os_file::filesize()
{
	HANDLE handle = m_handle;
	DWORD  result = GetFileSize(handle, NULL);

	if (result == INVALID_FILE_SIZE)
		return -1;
	return result;
}

// As fseek: 0 when it succeeds. Any other origin than the three gives -1.
VA(0x007cc2b0, 0x44)
long t_os_file::seek(long offset, int origin)
{
	HANDLE handle = m_handle;
	LONG   distance = offset;
	PLONG  high_distance = NULL;
	DWORD  method;
	DWORD  result;

	switch (origin)
	{
	case SEEK_SET:
		method = FILE_BEGIN;
		break;
	case SEEK_CUR:
		method = FILE_CURRENT;
		break;
	case SEEK_END:
		method = FILE_END;
		break;
	default:
		return -1;
	}
	result = SetFilePointer(handle, distance, high_distance, method);
	if (result == 0xffffffff)
		return 1;
	return 0;
}

// Unlike fread both return the number of bytes, not of items.
VA(0x007cc300, 0x31)
unsigned long t_os_file::read(void* data, unsigned long size, unsigned long count)
{
	HANDLE       handle = m_handle;
	LPVOID       buffer = data;
	DWORD        byte_count = size * count;
	DWORD        bytes_read = 0;
	LPOVERLAPPED overlapped = NULL;
	BOOL         result; // Dead in retail (never read): the caller gets the number of bytes

	result = ReadFile(handle, buffer, byte_count, &bytes_read, overlapped);
	return bytes_read;
}

VA(0x007cc340, 0x31)
unsigned long t_os_file::write(void const* data, unsigned long size, unsigned long count)
{
	HANDLE       handle = m_handle;
	LPCVOID      buffer = data;
	DWORD        byte_count = size * count;
	DWORD        bytes_written = 0;
	LPOVERLAPPED overlapped = NULL;
	BOOL         result; // Dead in retail (never read): the caller gets the number of bytes

	result = WriteFile(handle, buffer, byte_count, &bytes_written, overlapped);
	return bytes_written;
}

char* t_os_file::get_file_handle()
{
	return static_cast<char*>(m_handle);
}
