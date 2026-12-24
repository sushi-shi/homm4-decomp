// Comparison of strings without regard to case.
#ifndef STRING_INSENSITIVE_COMPARE_H
#define STRING_INSENSITIVE_COMPARE_H

#include <string>

int string_insensitive_compare(std::string const& left, std::string const& right);
int string_insensitive_compare(std::string const& left, char const* right);

inline int string_insensitive_compare(char const* left, std::string const& right)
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
