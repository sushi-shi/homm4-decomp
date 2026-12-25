#include "precompiled.h"

#include "abstract_resource_cache.h"

#include "resource_directory.h"
#include "va.h"

int t_abstract_cache_base::get_load_cost()
{
	return 0;
}

VA(0x00410080, 0x165)
t_abstract_resource_cache_base::t_abstract_resource_cache_base(std::string const& name)
	: m_name(name), m_is_valid(true)
{
	m_data_size = 0;
}

VA(0x00410210, 0x130)
std::string t_abstract_resource_cache_base::get_name()
{
	find_resource(0);
	return m_name;
}

VA(0x00410340, 0x1f2)
bool t_abstract_resource_cache_base::find_resource(t_resource_directory const* directory)
{
	if (!m_is_valid)
		return false;
	if (m_file.get() != 0)
		return true;

	std::string name = get_prefix();

	name += '.';
	name += m_name;
	name += ".h4d";
	m_name = name;

	t_resource_entry const* entry;

	if (directory != 0)
		entry = ::find_resource(name, *directory);
	else
		entry = ::find_resource(name);
	if (entry == 0)
	{
		m_is_valid = false;
		return false;
	}
	m_offset = entry->m_offset;
	m_file = entry->m_file;
	m_data_size = entry->m_uncompressed_size;
	m_name = entry->m_name;
	return true;
}

VA(0x00410540, 0xf)
int t_abstract_resource_cache_base::get_size()
{
	find_resource(0);
	return m_data_size;
}

VA(0x00410550, 0x147)
bool t_abstract_resource_cache_base::create(t_progress_handler* handler)
{
	if (!find_resource(0))
		return false;

	t_shared_ptr<std::streambuf> stream = m_file->get_stream(m_offset);

	if (stream.get() == 0)
	{
		m_is_valid = false;
		return false;
	}
	if (!read(*stream, handler))
	{
		release_memory();
		m_is_valid = false;
		return false;
	}
	check_memory();
	return true;
}
