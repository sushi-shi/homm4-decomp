#include "precompiled.h"

#include "resource_file_dir.h"

#include <assert.h>
#include <string.h>

#include "memory_buffer.h"
#include "streambuf_operators.h"

int const t_resource_file_dir::k_version = 5;

DATA_AT(0x009903d4)
static char const k_signature[] = "H4R";

static int const k_oldest_version = 2;
static int const k_version_with_aliases = 3;
static int const k_version_with_uncompressed_sizes = 4; // before, a compressed resource ends with it
static int const k_last_version_without_compression_kind = 4;

static int const k_signature_size = 3;
static int const k_header_size = 8;                  // the signature, the version and the offset of the directory
static int const k_unlimited = 1000000000;

VA(0x00801070, 0x13c)
t_resource_file_dir::t_resource_file_dir()
{
	clear();
}

VA(0x008012d0, 0x178)
void t_resource_file_dir::add(t_resource_dir_entry& entry)
{
	t_resource_dir_entry new_entry = entry;

	new_entry.m_offset = 0;
	new_entry.set_length(0);
	m_entries.push_back(new_entry);
}

// Dead in retail (never called): expanded in the constructor and in read.
void t_resource_file_dir::clear()
{
	t_empty_block block;

	m_entries.clear();
	m_empty_blocks.clear();
	m_version = k_version;
	m_offset = k_header_size;
	m_length = 0;
	block.m_offset = k_header_size;
	block.m_length = k_unlimited;
	m_empty_blocks.push_back(block);
}

// Version 3 added the aliases, version 4 the uncompressed sizes, and version 5 the
// kind of compression. Before version 4 every resource is compressed, and its last
// four bytes give the size.
VA(0x00801450, 0x5c7)
bool t_resource_file_dir::read(std::streambuf& stream)
{
	char                 signature[k_signature_size];
	t_resource_dir_entry entry;
	int                  count;

	entry.m_compression = k_default_compression;
	clear();
	stream.pubseekpos(0);
	::read(stream, signature, k_signature_size);
	if (memcmp(signature, k_signature, k_signature_size) != 0)
		return false;
	m_version = stream.sbumpc();
	if (m_version > k_version)
		return false;
	if (m_version < k_oldest_version)
		return false;
	m_offset = get<int>(stream);
	stream.pubseekpos(m_offset);
	stream >> count;
	m_entries.reserve(count);
	while (count--)
	{
		stream >> entry.m_offset;
		entry.set_length(get<int>(stream));
		if (m_version < k_version_with_uncompressed_sizes)
			entry.set_uncompressed_size(0);
		else
			entry.set_uncompressed_size(get<unsigned long>(stream));
		::read(stream, &entry.m_date, sizeof(entry.m_date));
		if (!read_string16(stream, entry.m_name))
			return false;
		if (!read_string16(stream, entry.m_directory))
			return false;
		if (m_version < k_version_with_aliases)
			entry.m_alias = "";
		else if (!read_string16(stream, entry.m_alias))
			return false;
		if (entry.m_alias.empty())
			allocate(entry.m_offset, entry.get_length());
		else
		{
			entry.m_offset = 0;
			entry.set_length(0);
		}
		if (m_version > k_last_version_without_compression_kind)
			entry.m_compression = get<unsigned long>(stream);
		m_entries.push_back(entry);
	}
	m_length = tell(stream) - m_offset;
	allocate(m_offset, m_length);
	if (m_version < k_version_with_uncompressed_sizes)
	{
		for (unsigned int i = 0; i < m_entries.size(); i++)
		{
			if (m_entries[i].m_alias.empty())
			{
				stream.pubseekpos(m_entries[i].m_offset + m_entries[i].get_length() - 4);
				m_entries[i].set_uncompressed_size(get<unsigned long>(stream));
			}
		}
	}
	return true;
}

// Takes a range out of the empty blocks.
VA(0x00801a20, 0xdf)
void t_resource_file_dir::allocate(int offset, int length)
{
	if (length == 0)
		return;

	std::list<t_empty_block>::iterator i = m_empty_blocks.begin();

	while (i != m_empty_blocks.end() && i->m_offset <= offset)
	{
		t_empty_block block = *i; // Dead in retail (never read)

		i++;
	}
	if (i != m_empty_blocks.begin())
		i--;

	bool          is_used_up = true;
	t_empty_block block = *i;
	t_empty_block rest; // of the block, behind the range and then in front of it

	assert(offset + length <= block.m_offset + block.m_length);
	rest.m_offset = offset + length;
	rest.m_length = block.m_offset + block.m_length - rest.m_offset;
	if (rest.m_length > 0)
	{
		*i = rest;
		is_used_up = false;
	}
	rest.m_offset = block.m_offset;
	rest.m_length = offset - block.m_offset;
	if (rest.m_length > 0)
	{
		if (!is_used_up)
			m_empty_blocks.insert(i, rest);
		else
		{
			*i = rest;
			is_used_up = false;
		}
	}
	if (is_used_up)
		m_empty_blocks.erase(i);
}

// Dead in retail (never called): expanded in both forms of write.
int t_resource_file_dir::allocate(int length)
{
	std::list<t_empty_block>::iterator i = m_empty_blocks.begin();

	while (i != m_empty_blocks.end())
	{
		if (i->m_length >= length)
		{
			int offset = i->m_offset;

			i->m_length -= length;
			i->m_offset += length;
			if (i->m_length == 0)
				m_empty_blocks.erase(i);
			return offset;
		}
		i++;
	}
	assert(false);
	return -1;
}

// Gives a range back, and joins it with its neighbors.
VA(0x00801b00, 0xf9)
void t_resource_file_dir::dispose(int offset, int length)
{
	if (length == 0)
		return;
	if (offset < k_header_size)
	{
		length -= k_header_size - offset;
		offset = k_header_size;
	}

	std::list<t_empty_block>::iterator i = m_empty_blocks.begin();
	t_empty_block                      block;

	while (i != m_empty_blocks.end() && i->m_offset < offset)
		i++;
	assert(i != m_empty_blocks.end());
	assert(offset + length <= i->m_offset);
	if (offset + length == i->m_offset)
	{
		i->m_offset = offset;
		i->m_length += length;
		block = *i;
	}
	else
	{
		block.m_offset = offset;
		block.m_length = length;
		m_empty_blocks.insert(i, block);
		i--;
	}
	if (i == m_empty_blocks.begin())
		return;
	i--;
	if (i->m_offset + i->m_length == block.m_offset)
	{
		i->m_length += block.m_length;
		i++;
		m_empty_blocks.erase(i);
	}
}

// An archive as the present version writes it. The directory lies wherever it fits, and the data of
// the entries in the rest of the file:
//
//     0       3         4        8
//     +-------+---------+--------+---------------+-----------+----------
//     | "H4R" | version | offset | data and gaps | directory | data ...
//     +-------+---------+--------+---------------+-----------+----------
//                           |                    ^
//                           +--------------------+
//
// The directory is the number of the entries in four bytes, and for each entry:
//
//     bytes   4        4        4         4      2 + n  2 + n       2 + n   4
//             +--------+--------+---------+------+------+-----------+-------+-------------+
//             | offset | length | in full | date | name | directory | alias | compression |
//             +--------+--------+---------+------+------+-----------+-------+-------------+
//
// `in full` is the length without the compression. A text has its length in two bytes in front of
// its letters. Version 2 has no alias, only versions 4 and 5 have the length in full, and only
// version 5 has the kind of compression.
VA(0x00801c00, 0x4af)
bool t_resource_file_dir::write(std::streambuf& stream)
{
	stream.pubseekpos(0);
	::write(stream, k_signature, k_signature_size);
	stream.sputc(k_version);

	t_memory_buffer buffer;

	buffer << m_entries.size();
	for (unsigned int index = 0; index < m_entries.size(); index++)
	{
		buffer << m_entries[index].m_offset;
		buffer << m_entries[index].get_length();
		put<unsigned long>(buffer, m_entries[index].get_uncompressed_size());
		::write(buffer, &m_entries[index].m_date, sizeof(m_entries[index].m_date));
		if (!write_string16(buffer, m_entries[index].m_name))
			return false;
		if (!write_string16(buffer, m_entries[index].m_directory))
			return false;
		if (!write_string16(buffer, m_entries[index].m_alias))
			return false;
		put(buffer, m_entries[index].m_compression);
	}
	dispose(m_offset, m_length);

	std::string data = buffer.copy_buffer();

	m_length = data.size();
	m_offset = allocate(m_length);
	stream << m_offset;
	stream.pubseekpos(m_offset);
	::write(stream, data.begin(), m_length);
	return true;
}

// Dead in retail (never called).
void t_resource_file_dir::remove(std::string const& name)
{
	std::vector<t_resource_dir_entry>::iterator i;

	for (i = m_entries.begin(); i != m_entries.end(); i++)
	{
		if (stricmp(i->m_name.c_str(), name.c_str()) == 0)
		{
			assert(i->get_length() == 0 || i->m_alias.empty());
			dispose(i->m_offset, i->get_length());
			m_entries.erase(i);
			break;
		}
	}
}

// Dead in retail (never called).
void t_resource_file_dir::rename(std::string const& old_name, std::string const& new_name)
{
	std::vector<t_resource_dir_entry>::iterator i;

	for (i = m_entries.begin(); i != m_entries.end(); i++)
	{
		if (stricmp(i->m_name.c_str(), old_name.c_str()) == 0)
		{
			i->m_name = new_name;
			break;
		}
	}
}

VA(0x008020b0, 0xb2)
void t_resource_file_dir::update(t_resource_dir_entry const& entry)
{
	std::vector<t_resource_dir_entry>::iterator i;

	for (i = m_entries.begin(); i != m_entries.end(); i++)
		if (stricmp(i->m_name.c_str(), entry.m_name.c_str()) == 0)
			break;
	if (i != m_entries.end())
		*i = entry;
}

// Writes the data of an entry, which is new or replaces one with the same name. The directory
// itself is written only when the file has none.
VA(0x00802170, 0x21c)
bool t_resource_file_dir::write(std::streambuf& stream, t_resource_dir_entry& entry, std::string const& data)
{
	std::vector<t_resource_dir_entry>::iterator i;

	for (i = m_entries.begin(); i != m_entries.end(); i++)
		if (stricmp(i->m_name.c_str(), entry.m_name.c_str()) == 0)
			break;
	if (i == m_entries.end())
	{
		m_entries.push_back(entry);
		i = m_entries.end();
		i--;
	}
	else
	{
		assert(i->get_length() == 0 || i->m_alias.empty());
		dispose(i->m_offset, i->get_length());
	}
	if (m_length == 0)
		write(stream);
	assert(entry.m_alias.empty());

	char const* size_position = data.begin() + data.size() - 4; // Dead in retail (never read)

	if (data.size() > 0 && entry.m_compression == k_uncompressed)
		entry.set_uncompressed_size(data.size());
	else if (data.size() > 0
	         && (entry.m_compression == k_fastest_compression || entry.m_compression == k_default_compression
	             || entry.m_compression == k_best_compression))
	{
		unsigned long const* size = reinterpret_cast<unsigned long const*>(data.begin() + data.size() - 4);

		entry.set_uncompressed_size(*size);
	}
	else
		entry.set_uncompressed_size(0);
	*i = entry;
	i->set_length(data.size());
	i->m_offset = allocate(data.size());

	int position = stream.pubseekpos(i->m_offset);

	assert(position == i->m_offset);
	::write(stream, data.begin(), data.size());
	entry = *i;
	return true;
}
