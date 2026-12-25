// All the resources that the archives of the game hold together.
#ifndef RESOURCE_DIRECTORY_H
#define RESOURCE_DIRECTORY_H

#include <map>
#include <string>
#include <vector>

#include "abstract_file.h"
#include "abstract_resource_file.h"
#include "counted_ptr.h"
#include "string_insensitive_compare.h"

struct t_resource_entry
{
	std::string                             m_name;
	int                                     m_offset;
	int                                     m_uncompressed_size;
	t_counted_ptr<t_abstract_resource_file> m_file;
}; // SIZE(t_resource_entry, 0x1c)

// Evidence: only Complete has it, the debug build has one directory for the whole program. The
// destructor (a copy stands at 0x005a9a40) fixes the kinds and the places of the members.
// Complete has the instances of the vector of entries in front of those of resource_file_dir.h,
// so this structure stands in a header. The debug build has them behind: there the three were
// variables of resource_dir.cpp.
struct t_resource_directory
{
	std::map<std::string, std::string, t_string_insensitive_less> m_aliases;
	std::map<std::string, int, t_string_insensitive_less>         m_indices;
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
int                            find_resource_offset(std::string name);
t_resource_entry const*        get_resource(int index);
int                            get_resource_count();

#endif
