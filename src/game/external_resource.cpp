#include "precompiled.h"

#include "external_resource.h"

#include <fstream>

#include "compressed_buffer.h"
#include "va.h"

VA(0x00712dc0, 0x19f)
t_external_resource::t_external_resource(char const* directory, char const* name)
{
	m_filename = directory;
	m_filename += '\\';
	m_filename += name;
}

VA(0x00712f80, 0x4a)
t_external_resource::~t_external_resource()
{
}

VA(0x00712fd0, 0x20b)
t_shared_ptr<std::streambuf> t_external_resource::get_stream(int offset)
{
	t_shared_ptr<std::filebuf> file(new std::filebuf);

	if (file->open(m_filename.c_str(), std::ios_base::in | std::ios_base::binary) == 0)
		return 0;
	file->pubseekpos(offset);
	return new t_inflate_buffer(file);
}

VA(0x00713440, 0x128)
std::string t_external_resource::get_filename()
{
	return m_filename;
}
