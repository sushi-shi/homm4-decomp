#include "precompiled.h"

#include "string_insensitive_compare.h"
#include "platform/runtime.h"
#include <string.h>

namespace
{
	inline i32 do_compare(char const* left, u32 left_length, char const* right, u32 right_length)
	{
		u32 length = left_length < right_length ? left_length : right_length;
		i32          result = platform::memicmp(left, right, length);

		if (result != 0)
			return result;
		return left_length - right_length;
	}
}

i32 string_insensitive_compare(std::string const& left, std::string const& right)
{
	return do_compare(left.c_str(), left.length(), right.c_str(), right.length());
}

i32 string_insensitive_compare(std::string const& left, char const* right)
{
	return do_compare(left.c_str(), left.length(), right, strlen(right));
}
