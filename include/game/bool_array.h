// An array of flags that is kept in maps and saved games, with a byte for each.
#ifndef BOOL_ARRAY_H
#define BOOL_ARRAY_H

#include <streambuf>
#include <vector>

class t_bool_array : public std::vector<bool>
{
public:
	t_bool_array()
	{
	}

	// The array grows until it has the element.
	bool& operator[](int index)
	{
		if (index >= size())
			insert(end(), index - static_cast<int>(size()) + 1, false);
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
