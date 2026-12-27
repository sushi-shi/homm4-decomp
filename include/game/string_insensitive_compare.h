// Comparison of strings without regard to case.
#ifndef STRING_INSENSITIVE_COMPARE_H
#define STRING_INSENSITIVE_COMPARE_H

#include <string>

#include "fixed_ints.h"

i32 string_insensitive_compare(std::string const& left, std::string const& right);
i32 string_insensitive_compare(std::string const& left, char const* right);

inline i32 string_insensitive_compare(char const* left, std::string const& right)
{
	return -string_insensitive_compare(right, left);
}

struct t_string_insensitive_less
{
	bool operator()(std::string const& left, std::string const& right) const
	{
		return string_insensitive_compare(left, right) < 0;
	}
};

#endif
