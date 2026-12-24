// A text file of rows and columns, as the tools made it from a spreadsheet.
#ifndef TABLE_H
#define TABLE_H

#include <assert.h>
#include <assert.h>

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
		assert(index >= 0);
		if (index >= size())
			return std::string();
		return begin()[index];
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
