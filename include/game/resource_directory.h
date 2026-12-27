// All the resources that the archives of the game hold together.
#ifndef RESOURCE_DIRECTORY_H
#define RESOURCE_DIRECTORY_H

#include <map>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "abstract_file.h"
#include "abstract_resource_file.h"
#include "counted_ptr.h"
#include "string_insensitive_compare.h"

struct t_resource_entry
{
	std::string                             m_name;
	i32                                     m_offset;
	i32                                     m_uncompressed_size;
	t_counted_ptr<t_abstract_resource_file> m_file;
};

struct t_resource_directory
{
	std::map<std::string, std::string, t_string_insensitive_less> m_aliases;
	std::map<std::string, i32, t_string_insensitive_less>         m_indices;
	std::vector<t_resource_entry>                                 m_entries;
};

// Without a directory these mean the one of the whole program.
bool                           add_resource_file(char const* file_name);
bool                           add_resource_file(char const* file_name, t_resource_directory& directory);
void                           add_resource_folder(char const* folder);
void                           close_resource_directory();
t_resource_entry const*        find_resource(std::string name);
t_resource_entry const*        find_resource(std::string name, t_resource_directory& directory);
t_counted_ptr<t_abstract_file> find_resource_file_handle(std::string name);
i32                            find_resource_offset(std::string name);
t_resource_entry const*        get_resource(i32 index);
i32                            get_resource_count();

#endif
