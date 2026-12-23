#include "precompiled.h"

#include "string_insensitive_compare.h"

#include "va.h"

namespace
{
	inline int do_compare(char const* left, unsigned int left_length, char const* right, unsigned int right_length)
	{
		unsigned int length = left_length < right_length ? left_length : right_length;
		int          result = _memicmp(left, right, length);

		if (result != 0)
			return result;
		return left_length - right_length;
	}
}

VA(0x00879620, 0x46)
int string_insensitive_compare(std::string const& left, std::string const& right)
{
	return do_compare(left.c_str(), left.length(), right.c_str(), right.length());
}

VA(0x00879670, 0x49)
int string_insensitive_compare(std::string const& left, char const* right)
{
	return do_compare(left.c_str(), left.length(), right, strlen(right));
}
