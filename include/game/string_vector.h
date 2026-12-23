// A list of strings that can be read from a file.
#ifndef STRING_VECTOR_H
#define STRING_VECTOR_H

#include <streambuf>
#include <string>
#include <vector>

class t_string_vector : public std::vector<std::string>
{
};

bool read(std::streambuf& stream, t_string_vector& result);
bool write(std::streambuf& stream, t_string_vector const& value);

#endif
