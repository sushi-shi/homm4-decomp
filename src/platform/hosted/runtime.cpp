#include "platform/runtime.h"

#include <cstdio>
#include <cstring>

namespace
{
	i32 lower(i32 value)
	{
		return value >= 'A' && value <= 'Z' ? value - 'A' + 'a' : value;
	}
}

// The runtime's loop of the "C" locale: the difference of the first pair of lowered bytes that differ, or of the
// zeros at the ends.
i32 platform::stricmp(char const* left, char const* right)
{
	i32 l;
	i32 r;

	do
	{
		l = lower(static_cast<u8>(*left++));
		r = lower(static_cast<u8>(*right++));
	} while (l != 0 && l == r);
	return l - r;
}

i32 platform::strnicmp(char const* left, char const* right, size_t count)
{
	i32 l = 0;
	i32 r = 0;

	for (; count > 0; --count)
	{
		l = lower(static_cast<u8>(*left++));
		r = lower(static_cast<u8>(*right++));
		if (l == 0 || l != r)
			break;
	}
	return count != 0 ? l - r : 0;
}

i32 platform::memicmp(void const* left, void const* right, size_t count)
{
	u8 const* l = static_cast<u8 const*>(left);
	u8 const* r = static_cast<u8 const*>(right);

	for (; count > 0; --count)
	{
		i32 difference = lower(*l++) - lower(*r++);

		if (difference != 0)
			return difference;
	}
	return 0;
}

char* platform::strlwr(char* text)
{
	for (char* at = text; *at != 0; ++at)
		*at = static_cast<char>(lower(static_cast<u8>(*at)));
	return text;
}

char* platform::strupr(char* text)
{
	for (char* at = text; *at != 0; ++at)
	{
		if (*at >= 'a' && *at <= 'z')
			*at = static_cast<char>(*at - 'a' + 'A');
	}
	return text;
}

char* platform::itoa(i32 value, char* buffer, i32 radix)
{
	char     digits[33];
	i32      count = 0;
	u32 rest = static_cast<u32>(value);
	char*    at = buffer;

	if (radix == 10 && value < 0)
	{
		*at++ = '-';
		rest = 0u - rest;
	}
	do
	{
		u32 digit = rest % static_cast<u32>(radix);

		digits[count++] = static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
		rest /= static_cast<u32>(radix);
	} while (rest != 0);
	while (count > 0)
		*at++ = digits[--count];
	*at = 0;
	return buffer;
}

i32 platform::vsnprintf(char* buffer, size_t size, char const* format, va_list arguments)
{
	va_list copy;

	va_copy(copy, arguments);

	i32 length = std::vsnprintf(nullptr, 0, format, copy);

	va_end(copy);
	if (length < 0)
		return -1;
	if (static_cast<size_t>(length) < size)
	{
		std::vsnprintf(buffer, size, format, arguments);
		return length;
	}

	// The runtime fills the buffer to its last byte and writes no zero. Exactly size characters are no failure.
	char* whole = new char[static_cast<size_t>(length) + 1];

	std::vsnprintf(whole, static_cast<size_t>(length) + 1, format, arguments);
	std::memcpy(buffer, whole, size);
	delete[] whole;
	return static_cast<size_t>(length) == size ? length : -1;
}

i32 platform::snprintf(char* buffer, size_t size, char const* format, ...)
{
	va_list arguments;

	va_start(arguments, format);

	i32 result = platform::vsnprintf(buffer, size, format, arguments);

	va_end(arguments);
	return result;
}
