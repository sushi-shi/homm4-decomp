// A table whose rows are found by the string in their first column.
#ifndef STRING_TABLE_H
#define STRING_TABLE_H

#include <streambuf>
#include <string>
#include <vector>

#include "table.h"

class t_string_table
{
public:
	t_string_table()
	{
	}
	t_string_table(t_string_table const& other);

	t_string_table& operator=(t_string_table const& other);

	void import(t_table const& table);
	void insert(std::string const& key, std::string const& value);
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	static std::vector<unsigned int> create_index_vector(t_table const& table);

	unsigned int const* do_find(std::string const& key) const;

	t_table                   m_table;
	std::vector<unsigned int> m_index;      // the rows in the order of their first strings
};

inline bool read(std::streambuf& stream, t_string_table& table)
{
	return table.read(stream);
}

#endif
