// A number with its name: the lines of the tables that enumerations and pools of
// images are made of.
#ifndef STRING_PAIR_H
#define STRING_PAIR_H

#include <string>

struct t_char_ptr_pair
{
	int         value;
	char const* name;
};

// For names that are made while the game runs.
struct t_string_pair
{
	int         value;
	std::string name;
}; // SIZE(t_string_pair, 0x14)

#endif
