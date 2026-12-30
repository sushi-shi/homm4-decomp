#include "precompiled.h"

#include "resource_file.h"

#include "compressed_buffer.h"
#include "shared_file.h"

t_resource_file::t_resource_file(t_counted_ptr<t_shared_file> file)
	: m_file(file)
{
}

t_resource_file::~t_resource_file()
{
}

t_shared_ptr<std::streambuf> t_resource_file::get_stream(int offset)
{
	t_shared_ptr<std::streambuf> file(new t_shared_file_buffer(m_file.get()));

	file->pubseekpos(offset);
	return new t_inflate_buffer(file);
}

std::string t_resource_file::get_filename()
{
	if (m_file.get() == NULL)
		return "";
	return m_file->get_filename();
}
