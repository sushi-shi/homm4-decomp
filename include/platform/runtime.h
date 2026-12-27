// The names of the Microsoft C runtime that the game was written with and the host's C library does not have. They
// do what the runtime of Visual C++ 6.0 does in the "C" locale, which the game never leaves.
#ifndef PLATFORM_RUNTIME_H
#define PLATFORM_RUNTIME_H

#include <stdarg.h>
#include <stddef.h>

#include "fixed_ints.h"

namespace platform
{
	// Compare without regard to the case of the ASCII letters: both sides are made lower case first, so '_' sorts
	// before a letter.
	i32 stricmp(char const* left, char const* right);
	i32 strnicmp(char const* left, char const* right, size_t count);
	i32 memicmp(void const* left, void const* right, size_t count);

	// Change the ASCII letters of a text where it stands, and return it.
	char* strlwr(char* text);
	char* strupr(char* text);

	// The number as text in a radix of 2 to 36. In radix 10 a negative number has its sign; in any other it is
	// taken as unsigned, as the runtime does.
	char* itoa(i32 value, char* buffer, i32 radix);

	// _vsnprintf and _snprintf: -1 if the text does not fit, and then the buffer has no zero at its end. The C
	// library's own return the length that would have been needed and always end the text.
	i32 vsnprintf(char* buffer, size_t size, char const* format, va_list arguments);
	i32 snprintf(char* buffer, size_t size, char const* format, ...);
}

#endif
