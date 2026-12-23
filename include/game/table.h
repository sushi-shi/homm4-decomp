// A text file of rows and columns, as the tools made it from a spreadsheet.
#ifndef TABLE_H
#define TABLE_H

#include <streambuf>
#include <string>
#include <vector>

#include "string_vector.h"

class t_table_row : public t_string_vector
{
public:
	// A row can be shorter than its table; the rest is empty.
	std::string operator[](int index) const
	{
		if (index < size())
			return t_string_vector::operator[](index);
		return "";
	}
};

class t_table : public std::vector<t_table_row>
{
public:
	int  get_column_count() const;
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

inline bool read(std::streambuf& stream, t_table& table)
{
	return table.read(stream);
}

#endif
