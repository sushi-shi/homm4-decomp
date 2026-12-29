#include "precompiled.h"

#include "resource_directory.h"

#include <fstream>
#include <io.h>

#include "directory_changer.h"
#include "external_resource.h"
#include "os_file.h"
#include "resource_file.h"
#include "resource_file_dir.h"
#include "shared_file.h"
#include "streambuf_operators.h"

namespace
{
	DATA_AT(0x00a78cb4)
	static char g_read_mode[] = "rb"; // not the string of add_resource_file

	DATA_AT(0x00ac1a00)
	static t_resource_directory g_directory;
}

// Null for a resource that does not exist or is not in a file.
//
// Evidence: the game has a second "rb" for this function alone, so it is not the pooled text
// of add_resource_file. The campaign editor drops the function and has no second "rb"
// either, although LINK keeps the plain data of a unit: the original's was a COMDAT, and
// which form gave that is open.
VA(0x007feda0, 0x1dd)
t_counted_ptr<t_abstract_file> find_resource_file_handle(std::string name)
{
	t_counted_ptr<t_os_file> no_file(NULL);
	t_resource_entry const*  entry = find_resource(name);

	if (entry == NULL)
		return no_file;

	std::string file_name = entry->m_file->get_filename();

	if (file_name.empty())
		return no_file;

	t_counted_ptr<t_os_file> file(new t_os_file);

	if (!file->open(file_name.c_str(), g_read_mode))
		return no_file;
	return file;
}

VA(0x007fef80, 0xe9)
int find_resource_offset(std::string name)
{
	t_resource_entry const* entry = find_resource(name);

	if (entry == NULL)
		return -1;
	return entry->m_offset;
}

// Dead in retail (never called): the archives stay open until the program ends.
void close_resource_directory()
{
	g_directory.m_entries.clear();
}

VA(0x007ff720, 0x1ea)
static void add_alias(std::string name, std::string alias, t_resource_directory& directory)
{
	std::map<std::string, std::string, t_string_insensitive_less>::const_iterator entry = directory.m_aliases.find(name);

	while (entry != directory.m_aliases.end())
	{
		name = entry->second;
		entry = directory.m_aliases.find(name);
	}
	if (string_insensitive_compare(name, alias) == 0)
		return;
	directory.m_aliases.insert(std::pair<std::string const, std::string>(alias, name));
}

// Adds the files of a folder that hold one resource each. They do not take the place of
// resources that are there already. The search is never closed.
//
// Retail bug: a file that is no archive gets the size of the one before it.
VA(0x007ff070, 0x671)
void add_resource_folder(char const* folder)
{
	t_resource_entry                                                entry;
	std::map<std::string, int, t_string_insensitive_less>::iterator found;
	long                                                            handle;
	t_directory_changer                                             directory_changer(folder);
	_finddata_t                                                     file_struct;

	handle = _findfirst("*.h4d", &file_struct);
	if (handle != -1)
	{
		do
		{
			if (g_directory.m_aliases.count(file_struct.name) > 0)
				continue;
			found = g_directory.m_indices.find(file_struct.name);
			if (found != g_directory.m_indices.end())
				continue;
			if (file_struct.attrib & _A_SUBDIR)
				continue;

			std::filebuf file;

			if (!file.open(file_struct.name, std::ios_base::in | std::ios_base::binary))
				continue;
			entry.m_name = file_struct.name;
			entry.m_offset = 0;

			t_resource_file_dir file_dir;

			if (file_dir.read(file))
			{
				if (file_dir.get_size() < 1)
					continue;
				else if (!file_dir[0].m_alias.empty())
				{
					add_alias(file_dir[0].m_alias, file_struct.name, g_directory);
					continue;
				}
				else
				{
					entry.m_offset = file_dir[0].m_offset;
					file.pubseekpos(entry.m_offset + file_dir[0].get_length() - 4);
					entry.m_uncompressed_size = get<unsigned long>(file);
				}
			}
			entry.m_file = new t_external_resource(folder, file_struct.name);

			int index = g_directory.m_entries.size();

			g_directory.m_entries.push_back(entry);
			g_directory.m_indices.insert(std::make_pair(entry.m_name, index));
		}
		while (_findnext(handle, &file_struct) == 0);
	}
}

VA(0x007ff910, 0x13)
bool add_resource_file(char const* file_name)
{
	return add_resource_file(file_name, g_directory);
}

VA(0x007ff930, 0x628)
bool add_resource_file(char const* file_name, t_resource_directory& directory)
{
	t_counted_ptr<t_shared_file> file(new t_shared_file(file_name, "rb", k_os_file_system));
	t_shared_ptr<std::streambuf> stream(new t_shared_file_buffer(file));

	if (!file->get_abstract_file()->is_open())
		return false;

	t_resource_file_dir                                             file_dir;
	t_resource_entry                                                entry;
	std::map<std::string, int, t_string_insensitive_less>::iterator found;
	int                                                             i;
	int                                                             index;

	if (!file_dir.read(*stream))
		return false;
	directory.m_entries.reserve(directory.m_entries.size() + file_dir.get_size());
	for (i = 0; i < file_dir.get_size(); i++)
	{
		if (directory.m_aliases.count(file_dir[i].m_name) > 0)
			continue;
		found = directory.m_indices.find(file_dir[i].m_name);
		if (found != directory.m_indices.end())
			continue;
		if (!file_dir[i].m_alias.empty())
		{
			add_alias(file_dir[i].m_alias, file_dir[i].m_name, directory);
			continue;
		}
		entry.m_name = file_dir[i].m_name;
		entry.m_offset = file_dir[i].m_offset;
		entry.m_file = new t_resource_file(file);
		stream->pubseekpos(entry.m_offset + file_dir[i].get_length() - 4);
		entry.m_uncompressed_size = file_dir[i].get_uncompressed_size();

		index = directory.m_entries.size();
		directory.m_entries.push_back(entry);
		directory.m_indices.insert(std::make_pair(entry.m_name, index));
	}
	return true;
}

VA(0x007fff60, 0x87)
t_resource_entry const* find_resource(std::string name)
{
	return find_resource(name, g_directory);
}

// Evidence: the directory is not const. In the Chinese edition (VC6 without a service pack)
// the first search of the loop is copied without a call of _Tree::end; the const one costs 41
// there and would be called.
VA(0x007ffff0, 0x18e)
t_resource_entry const* find_resource(std::string name, t_resource_directory& directory)
{
	std::map<std::string, std::string, t_string_insensitive_less>::const_iterator alias = directory.m_aliases.find(name);

	while (alias != directory.m_aliases.end())
	{
		name = alias->second;
		alias = directory.m_aliases.find(name);
	}

	std::map<std::string, int, t_string_insensitive_less>::iterator index = directory.m_indices.find(name);

	if (index == directory.m_indices.end())
		return NULL;
	return &directory.m_entries[index->second];
}

// Dead in retail (never called): only the editor calls it.
t_resource_entry const* get_resource(int index)
{
	return &g_directory.m_entries[index];
}

// Dead in retail (never called): only the editor calls it.
int get_resource_count()
{
	return g_directory.m_entries.size();
}
