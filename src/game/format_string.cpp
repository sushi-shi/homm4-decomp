#include "precompiled.h"

#include "format_string.h"

#include "va.h"

#include <stdio.h>

DATA(0x00aba8b0)
static char g_buffer[1024];

VA(0x0071d330, 0xdd)
std::string format_string_va_list(char const* format, va_list arguments)
{
	_vsnprintf(g_buffer, sizeof(g_buffer) - 1, format, arguments);
	return g_buffer;
}

VA(0x0071d410, 0xaa)
std::string format_string(char const* format, ...)
{
	va_list arguments;

	va_start(arguments, format);

	std::string result = format_string_va_list(format, arguments);

	va_end(arguments);
	return result;
}

VA(0x0071d4c0, 0x149)
std::string format_string(std::string format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	_vsnprintf(g_buffer, sizeof(g_buffer) - 1, format.c_str(), arguments);

	std::string result = g_buffer;

	va_end(arguments);
	return result;
}
