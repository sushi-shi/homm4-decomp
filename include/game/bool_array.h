// An array of flags that is kept in maps and saved games.
//
// Evidence: the debug map has the names of the class and its two functions; read adds elements of one byte with
// vector::insert, so the base is an ordinary std::vector<bool>.
#ifndef BOOL_ARRAY_H
#define BOOL_ARRAY_H

#include <streambuf>
#include <vector>

#include "va.h"

class t_bool_array : public std::vector<bool>
{
public:
	t_bool_array()
	{
	}
	t_bool_array(int size, bool value)
		: std::vector<bool>(size, value)
	{
	}

	// The array grows until it has the element.
	VA(0x00432d10, 0x1eb)
	bool& operator[](int index)
	{
		if (index >= size())
			insert(end(), index + 1 - size(), false);
		return begin()[index];
	}
	bool operator[](int index) const // false for what it does not have
	{
		if (index >= size())
			return false;
		return begin()[index];
	}

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

#endif
