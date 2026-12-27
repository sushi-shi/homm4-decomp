// The directory of an .h4r archive.
#ifndef RESOURCE_FILE_DIR_H
#define RESOURCE_FILE_DIR_H

#include <list>
#include <streambuf>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "compression.h"

struct t_resource_dir_entry
{
	t_resource_dir_entry()
	{
		m_offset = 0;
		m_date = 0;
		m_length = 0;
		m_uncompressed_size = 0;
		m_compression = k_default_compression;
	}

	t_resource_dir_entry& operator=(t_resource_dir_entry const& other)
	{
		m_offset = other.m_offset;
		m_date = other.m_date;
		m_name = other.m_name;
		m_directory = other.m_directory;
		m_alias = other.m_alias;
		m_compression = other.m_compression;
		m_length = other.get_length();
		m_uncompressed_size = other.get_uncompressed_size();
		return *this;
	}

	i32 get_length() const
	{
		return m_length;
	}
	u32 get_uncompressed_size() const
	{
		return m_uncompressed_size;
	}
	void set_length(i32 length)
	{
		m_length = length;
	}
	void set_uncompressed_size(u32 size)
	{
		m_uncompressed_size = size;
	}

	i32         m_offset;
	i32         m_date;
	std::string m_name;
	std::string m_directory;
	std::string m_alias;                 // of an entry that has no data of its own: the name of the one it stands for
	i32         m_compression;

private:
	i32           m_length;
	u32           m_uncompressed_size;
};

class t_resource_file_dir
{
public:
	static i32 const k_version;

	t_resource_file_dir();

	void add(t_resource_dir_entry& entry);
	void clear();
	i32  get_size() const
	{
		return m_entries.size();
	}
	t_resource_dir_entry& operator[](i32 index)
	{
		return m_entries[index];
	}
	bool read(std::streambuf& stream);
	void remove(std::string const& name);
	void rename(std::string const& old_name, std::string const& new_name);
	void update(t_resource_dir_entry const& entry);
	bool write(std::streambuf& stream);
	bool write(std::streambuf& stream, t_resource_dir_entry& entry, std::string const& data);

protected:
	struct t_empty_block
	{
		i32 m_offset;
		i32 m_length;
	};

	i32  allocate(i32 length);
	void allocate(i32 offset, i32 length);
	void dispose(i32 offset, i32 length);

	i32                               m_offset;         // of the directory in the file
	i32                               m_length;
	i32                               m_version;
	std::vector<t_resource_dir_entry> m_entries;
	std::list<t_empty_block>          m_empty_blocks;   // in the order of their offsets
};

#endif
