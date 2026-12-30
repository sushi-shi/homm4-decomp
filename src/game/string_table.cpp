#include "precompiled.h"

#include "string_table.h"

#include <algorithm>

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"

DATA_AT(0x00995630)
char const t_resource_traits<t_string_table>::prefix[] = "strings";
DATA_AT(0x00995638)
char const t_resource_traits<t_string_table>::extension[] = "txt";

namespace
{
	class t_compare_keys
	{
	public:
		t_compare_keys(t_table const& table)
			: m_table(table)
		{
		}

		bool operator()(unsigned int left, unsigned int right) const
		{
			return string_insensitive_compare(m_table[left][t_string_table::k_column_key],
			                                  m_table[right][t_string_table::k_column_key]) < 0;
		}
		bool operator()(unsigned int row, std::string const& key) const
		{
			return string_insensitive_compare(m_table[row][t_string_table::k_column_key], key) < 0;
		}

	private:
		t_table const& m_table;
	};

	// A row without a key or with a comment for a key is no entry.
	inline bool is_table_entry(t_string_vector const& row)
	{
		if (row.size() < t_string_table::k_column_count)
			return false;

		std::string const& key = row.front();

		return !key.empty() && (key.length() < 2 || key[0] != '/' || key[1] != '/');
	}
}

// Dead in retail (never called).
std::vector<unsigned int> t_string_table::create_index_vector(t_table const& table)
{
	std::vector<unsigned int> result;
	t_table::const_iterator   first = table.begin();
	t_table::const_iterator   last = table.end();
	t_table::const_iterator   row;

	for (row = first; row != last; row++)
	{
		if (is_table_entry(*row))
			result.push_back(row - first);
	}
	std::sort(result.begin(), result.end(), t_compare_keys(table));
	return result;
}

// Dead in retail (never called).
t_string_table::t_string_table(t_string_table const& other)
	: m_table(other.m_table), m_index(other.m_index)
{
}

// Dead in retail (never called): the same texts with a dot and the suffix behind each key,
// as in "no_room.dwelling".
//
// Evidence: the campaign editor of Complete has it, byte for byte (0x00638c80).
t_string_table::t_string_table(t_string_table const& other, std::string const& suffix)
	: m_table(other.m_table)
{
	t_table::iterator last = m_table.end();
	t_table::iterator row;

	for (row = m_table.begin(); row != last; row++)
	{
		if (is_table_entry(*row))
		{
			std::string& key = row->front();

			key += '.';
			key += suffix;
		}
	}
	create_index_vector(m_table).swap(m_index);
}

// Dead in retail (never called).
unsigned int const* t_string_table::do_find(std::string const& key) const
{
	std::vector<unsigned int>::const_iterator position
	    = std::lower_bound(m_index.begin(), m_index.end(), key, t_compare_keys(m_table));

	if (position == m_index.end() || string_insensitive_compare(m_table[*position][k_column_key], key) != 0)
		return m_index.end();
	return position;
}

// Dead in retail (never called).
void t_string_table::import(t_table const& table)
{
	t_table new_table = table;

	create_index_vector(table).swap(m_index);
	new_table.swap(m_table);
}

// Dead in retail (never called): operator[] of a row gives a copy, so a new row keeps empty strings
// and an old one its text.
void t_string_table::insert(std::string const& key, std::string const& value)
{
	std::vector<unsigned int>::iterator position
	    = std::lower_bound(m_index.begin(), m_index.end(), key, t_compare_keys(m_table));

	if (position == m_index.end() || string_insensitive_compare(m_table[*position][k_column_key], key) != 0)
	{
		m_index.insert(position, m_table.size());
		m_table.push_back(t_table_row());
		m_table.back().resize(k_column_count);
		m_table.back()[k_column_key] = key;
		m_table.back()[k_column_text] = value;
	}
	else
		m_table[*position][k_column_text] = value;
}

// The table, then the number of its index entries and the entries, each in 32 bits.
VA(0x008796e0, 0x209)
bool t_string_table::read(std::streambuf& stream)
{
	t_table                   table;
	std::vector<unsigned int> index;

	if (!table.read(stream))
		return false;
	try
	{
		int count = get<int>(stream);
		int i;

		index.resize(count);
		for (i = 0; i < count; i++)
			index[i] = get<unsigned int>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	table.swap(m_table);
	index.swap(m_index);
	return true;
}

// Dead in retail (never called).
bool t_string_table::write(std::streambuf& stream) const
{
	if (!m_table.write(stream))
		return false;
	try
	{
		std::vector<unsigned int>::const_iterator row;

		put<int>(stream, m_index.size());
		for (row = m_index.begin(); row != m_index.end(); row++)
			put<int>(stream, *row);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

// Dead in retail (never called).
t_string_table& t_string_table::operator=(t_string_table const& other)
{
	t_string_table copy = other;

	copy.m_table.swap(m_table);
	copy.m_index.swap(m_index);
	return *this;
}
