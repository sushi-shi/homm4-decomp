#include "precompiled.h"

#include "format_string.h"

#include <stdio.h>
#include "platform/runtime.h"

static char g_buffer[1024];

std::string format_string_va_list(char const* format, va_list arguments)
{
	platform::vsnprintf(g_buffer, sizeof(g_buffer) - 1, format, arguments);
	return g_buffer;
}

std::string format_string(char const* format, ...)
{
	va_list arguments;

	va_start(arguments, format);

	std::string result = format_string_va_list(format, arguments);

	va_end(arguments);
	return result;
}

std::string format_string(std::string format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	platform::vsnprintf(g_buffer, sizeof(g_buffer) - 1, format.c_str(), arguments);

	std::string result = g_buffer;

	va_end(arguments);
	return result;
}
