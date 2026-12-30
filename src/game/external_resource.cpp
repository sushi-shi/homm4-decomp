#include "precompiled.h"

#include "external_resource.h"

#include <fstream>

#include "compressed_buffer.h"
#include "platform/file.h"

t_external_resource::t_external_resource(char const* directory, char const* name)
{
	m_filename = directory;
	m_filename += '\\';
	m_filename += name;
}

t_external_resource::~t_external_resource()
{
}

t_shared_ptr<std::streambuf> t_external_resource::get_stream(i32 offset)
{
	t_shared_ptr<std::filebuf> file(new std::filebuf);

	if (file->open(platform::file_to_read(m_filename.c_str()).c_str(), std::ios_base::in | std::ios_base::binary) == NULL)
		return NULL;
	file->pubseekpos(offset);
	return new t_inflate_buffer(file);
}

std::string t_external_resource::get_filename()
{
	return m_filename;
}
