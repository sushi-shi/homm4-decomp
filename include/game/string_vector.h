// A list of strings that can be read from a file.
#ifndef STRING_VECTOR_H
#define STRING_VECTOR_H

#include <streambuf>
#include <string>
#include <vector>

#include "resource_traits.h"

class t_string_vector : public std::vector<std::string>
{
}; // SIZE(t_string_vector, 0x10)

template <>
class t_resource_traits<t_string_vector>
{
public:
	static char const prefix[];
	static char const extension[];
};

bool read(std::streambuf& stream, t_string_vector& result);
bool write(std::streambuf& stream, t_string_vector const& strings);

#endif
