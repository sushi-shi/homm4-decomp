// The directory of an .h4r archive.
#ifndef RESOURCE_FILE_DIR_H
#define RESOURCE_FILE_DIR_H

#include <list>
#include <streambuf>
#include <string>
#include <vector>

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

	int get_length() const
	{
		return m_length;
	}
	unsigned long get_uncompressed_size() const
	{
		return m_uncompressed_size;
	}
	void set_length(int length)
	{
		m_length = length;
	}
	void set_uncompressed_size(unsigned long size)
	{
		m_uncompressed_size = size;
	}

	int         m_offset;
	long        m_date;
	std::string m_name;
	std::string m_directory;
	std::string m_alias;                 // of an entry that has no data of its own: the name of the one it stands for
	long        m_compression;

private:
	int           m_length;
	unsigned long m_uncompressed_size;
}; // SIZE(t_resource_dir_entry, 0x44)

class t_resource_file_dir
{
public:
	static int const k_version;

	t_resource_file_dir();

	void add(t_resource_dir_entry& entry);
	void clear();
	int  get_size() const
	{
		return m_entries.size();
	}
	t_resource_dir_entry& operator[](int index)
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
		int m_offset;
		int m_length;
	};

	int  allocate(int length);
	void allocate(int offset, int length);
	void dispose(int offset, int length);

	int                               m_offset;         // of the directory in the file
	int                               m_length;
	int                               m_version;
	std::vector<t_resource_dir_entry> m_entries;
	std::list<t_empty_block>          m_empty_blocks;   // in the order of their offsets
};

#endif
