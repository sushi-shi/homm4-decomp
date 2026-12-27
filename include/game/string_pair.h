// A number with its name: the lines of the tables that enumerations and pools of
// images are made of.
#ifndef STRING_PAIR_H
#define STRING_PAIR_H

#include <string>

#include "fixed_ints.h"

struct t_char_ptr_pair
{
	i32         value;
	char const* name;
};

// For names that are made while the game runs.
struct t_string_pair
{
	i32         value;
	std::string name;
};

#endif
