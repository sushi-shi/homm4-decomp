#include "platform/runtime.h"

#include <cstdio>
#include <cstring>

namespace
{
	int lower(int value)
	{
		return value >= 'A' && value <= 'Z' ? value - 'A' + 'a' : value;
	}
}

// The runtime's loop of the "C" locale: the difference of the first pair of lowered bytes that differ, or of the
// zeros at the ends.
int platform::stricmp(char const* left, char const* right)
{
	int l;
	int r;

	do
	{
		l = lower(static_cast<unsigned char>(*left++));
		r = lower(static_cast<unsigned char>(*right++));
	} while (l != 0 && l == r);
	return l - r;
}

int platform::strnicmp(char const* left, char const* right, size_t count)
{
	int l = 0;
	int r = 0;

	for (; count > 0; --count)
	{
		l = lower(static_cast<unsigned char>(*left++));
		r = lower(static_cast<unsigned char>(*right++));
		if (l == 0 || l != r)
			break;
	}
	return count != 0 ? l - r : 0;
}

int platform::memicmp(void const* left, void const* right, size_t count)
{
	unsigned char const* l = static_cast<unsigned char const*>(left);
	unsigned char const* r = static_cast<unsigned char const*>(right);

	for (; count > 0; --count)
	{
		int difference = lower(*l++) - lower(*r++);

		if (difference != 0)
			return difference;
	}
	return 0;
}

char* platform::strlwr(char* text)
{
	for (char* at = text; *at != 0; ++at)
		*at = static_cast<char>(lower(static_cast<unsigned char>(*at)));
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

char* platform::itoa(int value, char* buffer, int radix)
{
	char     digits[33];
	int      count = 0;
	unsigned rest = static_cast<unsigned>(value);
	char*    at = buffer;

	if (radix == 10 && value < 0)
	{
		*at++ = '-';
		rest = 0u - rest;
	}
	do
	{
		unsigned digit = rest % static_cast<unsigned>(radix);

		digits[count++] = static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
		rest /= static_cast<unsigned>(radix);
	} while (rest != 0);
	while (count > 0)
		*at++ = digits[--count];
	*at = 0;
	return buffer;
}

int platform::vsnprintf(char* buffer, size_t size, char const* format, va_list arguments)
{
	va_list copy;

	va_copy(copy, arguments);

	int length = std::vsnprintf(nullptr, 0, format, copy);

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

int platform::snprintf(char* buffer, size_t size, char const* format, ...)
{
	va_list arguments;

	va_start(arguments, format);

	int result = platform::vsnprintf(buffer, size, format, arguments);

	va_end(arguments);
	return result;
}
