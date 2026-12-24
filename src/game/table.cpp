#include "precompiled.h"

#include "table.h"

#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x0099582c)
char const t_resource_traits<t_table>::prefix[] = "table";
DATA(0x00995834)
char const t_resource_traits<t_table>::extension[] = "txt";

// Dead in retail (never called):
int t_table::get_column_count() const
{
	int            result = 0;
	const_iterator row;

	for (row = begin(); row < end(); row++)
	{
		if (row->size() > result)
			result = row->size();
	}
	return result;
}

// The number of rows in 32 bits, then each row as a list of strings.
VA(0x0087d820, 0x175)
bool t_table::read(std::streambuf& stream)
{
	int      count = get<int>(stream);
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

// Dead in retail (never called):
bool t_table::write(std::streambuf& stream) const
{
	int            count = size();
	const_iterator row;

	put<int>(stream, count);
	row = begin();
	while (count--)
	{
		if (!::write(stream, *row))
			return false;
		row++;
	}
	return true;
}
