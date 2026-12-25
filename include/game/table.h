// A text file of rows and columns, as the tools made it from a spreadsheet.
#ifndef TABLE_H
#define TABLE_H

#include <assert.h>
#include <streambuf>
#include <string>
#include <vector>

#include "resource_traits.h"
#include "string_vector.h"

class t_table_row : public t_string_vector
{
public:
	// A row can be shorter than its table; the rest is empty.
	std::string operator[](int arg) const
	{
		assert(arg >= 0);
		if (arg >= size())
			return std::string();
		return begin()[arg];
	}
}; // SIZE(t_table_row, 0x10)

class t_table : public std::vector<t_table_row>
{
public:
	int  get_column_count() const;
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

template <>
class t_resource_traits<t_table>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_table& table)
{
	return table.read(stream);
}

#endif
