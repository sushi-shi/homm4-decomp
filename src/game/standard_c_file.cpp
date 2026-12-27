#include "precompiled.h"

#include "standard_c_file.h"

#include "platform/file.h"

t_standard_c_file::t_standard_c_file()
{
	m_state = k_file_closed;
	m_file = 0;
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
	if (file == 0)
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
	m_file = 0;
	return true;
}

long t_standard_c_file::filesize()
{
	if (m_state == k_file_closed)
		return 0;

	long position = ftell(m_file);
	long result;

	if (position < 0)
		return 0;
	fseek(m_file, 0, SEEK_END);
	result = ftell(m_file);
	if (fseek(m_file, position, SEEK_SET) != 0)
		return 0;
	return result;
}

long t_standard_c_file::seek(long offset, int origin)
{
	if (m_state == k_file_closed)
		return 0;
	return fseek(m_file, offset, origin);
}

unsigned long t_standard_c_file::read(void* data, unsigned long size, unsigned long count)
{
	if (m_state == k_file_closed)
		return 0;
	return fread(data, size, count, m_file);
}

unsigned long t_standard_c_file::write(void const* data, unsigned long size, unsigned long count)
{
	if (m_state == k_file_closed)
		return 0;
	return fwrite(data, size, count, m_file);
}

FILE* t_standard_c_file::get_file_handle()
{
	return 0;
}
