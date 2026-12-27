#include "precompiled.h"

#include "string_insensitive_compare.h"
#include "platform/runtime.h"
#include <string.h>

namespace
{
	inline int do_compare(char const* left, unsigned int left_length, char const* right, unsigned int right_length)
	{
		unsigned int length = left_length < right_length ? left_length : right_length;
		int          result = platform::memicmp(left, right, length);

		if (result != 0)
			return result;
		return left_length - right_length;
	}
}

int string_insensitive_compare(std::string const& left, std::string const& right)
{
	return do_compare(left.c_str(), left.length(), right.c_str(), right.length());
}

int string_insensitive_compare(std::string const& left, char const* right)
{
	return do_compare(left.c_str(), left.length(), right, strlen(right));
}
