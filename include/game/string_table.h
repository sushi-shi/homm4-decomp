// A table whose rows are found by the string in their first column.
#ifndef STRING_TABLE_H
#define STRING_TABLE_H

#include <streambuf>
#include <string>
#include <utility>
#include <vector>

#include "resource_traits.h"
#include "table.h"

class t_string_table_const_iterator;

class t_string_table
{
public:
	// What the game reads of a row. An entry has both.
	enum t_column
	{
		k_column_key,
		k_column_text,
		k_column_count
	};

	t_string_table()
	{
	}
	t_string_table(t_string_table const& other);
	t_string_table(t_string_table const& other, std::string const& suffix);

	t_string_table& operator=(t_string_table const& other);

	void import(t_table const& table);
	void insert(std::string const& key, std::string const& value);
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

	t_string_table_const_iterator begin() const;
	t_string_table_const_iterator end() const;
	// Evidence: no function of the game calls it. The campaign editor's dialogs do, and there it
	// stands inside of its caller: do_find, and an iterator made of the place in the index.
	t_string_table_const_iterator find(std::string const& key) const;
	unsigned int                  size() const
	{
		return m_index.size();
	}

private:
	friend class t_string_table_const_iterator;

	static std::vector<unsigned int> create_index_vector(t_table const& table);

	unsigned int const* do_find(std::string const& key) const;

	t_table                   m_table;
	std::vector<unsigned int> m_index;      // the rows in the order of their first strings
};

template <>
class t_resource_traits<t_string_table>
{
public:
	static char const prefix[];
	static char const extension[];
};

// Goes through the rows in the order of their first strings and gives the first
// two strings of each.
class t_string_table_const_iterator
{
public:
	// It has no place yet, like a pointer without a value.
	//
	// Evidence: nothing in the game uses it. translate_text of the campaign editor declares its
	// result with it, and gives it a place inside of a block that ends the life of the name.
	t_string_table_const_iterator()
	{
	}
	t_string_table_const_iterator(t_string_table const& table, unsigned int index)
		: m_table(&table), m_index(index)
	{
	}

	t_string_table_const_iterator& operator++()
	{
		m_index++;
		return *this;
	}
	t_string_table_const_iterator operator++(int)
	{
		t_string_table_const_iterator result = *this;

		m_index++;
		return result;
	}

	std::pair<std::string, std::string> const operator*() const
	{
		t_string_vector const& row = m_table->m_table[m_table->m_index[m_index]];

		return std::pair<std::string, std::string>(row[t_string_table::k_column_key],
		                                           row[t_string_table::k_column_text]);
	}
	// Evidence: no function of the game uses it. The campaign editor has a function of the iterator
	// that calls operator* and copies both strings into an object that it returns, and its caller
	// reads the second string of that object: `i->second`. The name of the class is ours.
	class t_pointer
	{
	public:
		t_pointer(std::pair<std::string, std::string> const& value)
			: m_value(value)
		{
		}

		std::pair<std::string, std::string> const* operator->() const
		{
			return &m_value;
		}

	private:
		std::pair<std::string, std::string> m_value;
	};
	t_pointer operator->() const
	{
		return t_pointer(**this);
	}

	friend bool operator==(t_string_table_const_iterator const& left, t_string_table_const_iterator const& right);

private:
	t_string_table const* m_table;
	unsigned int          m_index;
};

inline bool operator==(t_string_table_const_iterator const& left, t_string_table_const_iterator const& right)
{
	return left.m_table == right.m_table && left.m_index == right.m_index;
}

inline bool operator!=(t_string_table_const_iterator const& left, t_string_table_const_iterator const& right)
{
	return !(left == right);
}

inline t_string_table_const_iterator t_string_table::begin() const
{
	return t_string_table_const_iterator(*this, 0);
}

inline t_string_table_const_iterator t_string_table::end() const
{
	return t_string_table_const_iterator(*this, m_index.size());
}

inline t_string_table_const_iterator t_string_table::find(std::string const& key) const
{
	return t_string_table_const_iterator(*this, do_find(key) - m_index.begin());
}

inline bool read(std::streambuf& stream, t_string_table& table)
{
	return table.read(stream);
}

#endif
