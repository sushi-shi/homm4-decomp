#include "precompiled.h"

#include "table.h"

#include "resource_traits.h"
#include "streambuf_operators.h"

char const t_resource_traits<t_table>::prefix[] = "table";
char const t_resource_traits<t_table>::extension[] = "txt";

// Never called.
i32 t_table::get_column_count() const
{
	i32            result = 0;
	const_iterator row;

	for (row = begin(); row < end(); row++)
	{
		if (row->size() > result)
			result = row->size();
	}
	return result;
}

// The number of rows in 32 bits, then each row as a list of strings.
bool t_table::read(std::streambuf& stream)
{
	i32      count = get<i32>(stream);
	iterator row;

	resize(count);
	row = begin();
	while (count--)
	{
		if (!::read(stream, *row))
			return false;
		row++;
	}
	return true;
}

// Never called.
bool t_table::write(std::streambuf& stream) const
{
	i32            count = size();
	const_iterator row = begin();

	put<i32>(stream, count);
	while (row != end())
	{
		if (!::write(stream, *row))
			return false;
		row++;
	}
	return true;
}
