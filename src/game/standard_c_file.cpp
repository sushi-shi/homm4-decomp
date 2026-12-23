#include "precompiled.h"

#include "standard_c_file.h"

#include "va.h"

VA(0x00874290, 0x2a)
t_standard_c_file::t_standard_c_file()
{
	m_state = k_file_closed;
	m_file = 0;
}

VA(0x008742e0, 0x7a)
t_standard_c_file::~t_standard_c_file()
{
	close();
}

VA(0x00874360, 0x34)
bool t_standard_c_file::open(char const* name, char const* mode)
{
	FILE* file;

	close();
	file = fopen(name, mode);
	if (file == 0)
		return false;
	m_state = k_file_open;
	m_file = file;
	return true;
}

VA(0x008743a0, 0x2e)
bool t_standard_c_file::close()
{
	if (m_state == k_file_open && fclose(m_file) != 0)
		return false;
	m_state = k_file_closed;
	m_file = 0;
	return true;
}

VA(0x008743d0, 0x72)
long t_standard_c_file::filesize()
{
	if (m_state == k_file_closed)
		return 0;

	fpos_t position = 0;
	long   result;

	if (fgetpos(m_file, &position) != 0)
		return 0;
	fseek(m_file, 0, SEEK_END);
	result = ftell(m_file);
	if (fsetpos(m_file, &position) != 0)
		return 0;
	return result;
}

VA(0x00874450, 0x24)
long t_standard_c_file::seek(long offset, int origin)
{
	if (m_state == k_file_closed)
		return 0;
	return fseek(m_file, offset, origin);
}

VA(0x00874480, 0x29)
unsigned long t_standard_c_file::read(void* data, unsigned long size, unsigned long count)
{
	if (m_state == k_file_closed)
		return 0;
	return fread(data, size, count, m_file);
}

VA(0x008744b0, 0x29)
unsigned long t_standard_c_file::write(void const* data, unsigned long size, unsigned long count)
{
	if (m_state == k_file_closed)
		return 0;
	return fwrite(data, size, count, m_file);
}

char* t_standard_c_file::get_file_handle()
{
	return 0;
}
