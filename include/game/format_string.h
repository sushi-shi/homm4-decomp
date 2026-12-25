// printf into a std::string. A text ends after 1,023 characters.
#ifndef FORMAT_STRING_H
#define FORMAT_STRING_H

#include <stdarg.h>
#include <string>

std::string format_string(char const* format, ...);
std::string format_string(std::string format, ...);
std::string format_string_va_list(char const* format, va_list arguments);

#endif
