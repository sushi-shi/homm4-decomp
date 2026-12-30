#include "precompiled.h"

#include "resource_file.h"

#include "compressed_buffer.h"
#include "shared_file.h"

VA(0x00800c80, 0x3d)
t_resource_file::t_resource_file(t_counted_ptr<t_shared_file> file)
	: m_file(file)
{
}

VA(0x00800ce0, 0x57)
t_resource_file::~t_resource_file()
{
}

VA(0x00800d40, 0x15f)
t_shared_ptr<std::streambuf> t_resource_file::get_stream(int offset)
{
	t_shared_ptr<std::streambuf> file(new t_shared_file_buffer(m_file.get()));

	file->pubseekpos(offset);
	return new t_inflate_buffer(file);
}

VA(0x00800ea0, 0x80)
std::string t_resource_file::get_filename()
{
	if (m_file.get() == NULL)
		return "";
	return m_file->get_filename();
}
