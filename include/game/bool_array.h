// An array of flags that is kept in maps and saved games, with a byte for each.
#ifndef BOOL_ARRAY_H
#define BOOL_ARRAY_H

#include <streambuf>

#include "fixed_ints.h"
#include "bool_vector.h"

class t_bool_array : public t_bool_vector
{
public:
	// The array grows until it has the element.
	bool& operator[](i32 index)
	{
		if (index >= size())
			insert(end(), index - static_cast<i32>(size()) + 1, false);
		return begin()[index];
	}
	bool operator[](i32 index) const // false for what it does not have
	{
		if (index >= size())
			return false;
		return begin()[index];
	}

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

#endif
