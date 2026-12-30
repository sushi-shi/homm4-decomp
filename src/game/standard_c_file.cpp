#include "precompiled.h"

#include "standard_c_file.h"

#include "platform/file.h"

t_standard_c_file::t_standard_c_file()
{
	m_state = k_file_closed;
	m_file = NULL;
}

t_standard_c_file::~t_standard_c_file()
{
	close();
}

bool t_standard_c_file::open(char const* name, char const* mode)
{
	FILE* file;

	close();
	file = platform::open_file(name, mode);
	if (file == NULL)
		return false;
	m_state = k_file_open;
	m_file = file;
	return true;
}

bool t_standard_c_file::close()
{
	if (m_state == k_file_open && fclose(m_file) != 0)
		return false;
	m_state = k_file_closed;
	m_file = NULL;
	return true;
}

i32 t_standard_c_file::filesize()
{
	if (m_state == k_file_closed)
		return 0;

	i32 position = ftell(m_file);
	i32   result;

	if (position < 0)
		return 0;
	fseek(m_file, 0, SEEK_END);
	result = ftell(m_file);
	if (fseek(m_file, position, SEEK_SET) != 0)
		return 0;
	return result;
}

i32 t_standard_c_file::seek(i32 offset, i32 origin)
{
	if (m_state == k_file_closed)
		return 0;
	return fseek(m_file, offset, origin);
}

u32 t_standard_c_file::read(void* data, u32 size, u32 count)
{
	if (m_state == k_file_closed)
		return 0;
	return fread(data, size, count, m_file);
}

u32 t_standard_c_file::write(void const* data, u32 size, u32 count)
{
	if (m_state == k_file_closed)
		return 0;
	return fwrite(data, size, count, m_file);
}

FILE* t_standard_c_file::get_file_handle()
{
	return NULL;
}
