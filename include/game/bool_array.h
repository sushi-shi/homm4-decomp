// An array of flags that is kept in maps and saved games.
//
// Evidence: the debug map has the names of the class and its two functions; read adds elements of one byte with
// vector::insert, so the base is an ordinary std::vector<bool>.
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
	t_bool_array(int size, bool value)
		: std::vector<bool>(size, value)
	{
	}

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

#endif
