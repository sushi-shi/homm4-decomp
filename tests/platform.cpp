#include "fixed_ints.h"
// What the platform promises without an installed game.
#include "platform/random.h"
#include "platform/runtime.h"

#include <cstdio>
#include <cstring>

namespace
{
	i32 g_failures = 0;

	void check(bool passed, char const* what)
	{
		if (!passed)
		{
			std::printf("FAILED: %s\n", what);
			++g_failures;
		}
	}

	// The first values of the Microsoft runtime's rand() for seed 1, which every program built with it prints.
	void random_sequence()
	{
		static i32 const first[] = { 41, 18467, 6334, 26500, 19169, 15724, 11478, 29358, 26962, 24464 };

		for (i32 value : first)
			check(platform::msvc_rand() == value, "rand() after seed 1");
		platform::msvc_srand(0);
		check(platform::msvc_rand() == 38, "rand() after srand(0)");
		check(platform::msvc_rand() == 7719, "second rand() after srand(0)");
		platform::msvc_srand(1);
		check(platform::msvc_rand() == 41, "rand() after srand(1)");
	}

	void runtime_names()
	{
		char text[16] = "Heroes IV_x";
		char number[40];
		char small[4];

		check(platform::stricmp("ABC", "abc") == 0, "stricmp ignores case");
		check(platform::stricmp("a_b", "aBb") < 0, "stricmp compares in lower case: '_' is below 'b'");
		check(platform::stricmp("abc", "ab") > 0, "stricmp of a longer text");
		check(platform::strnicmp("ABCx", "abcy", 3) == 0, "strnicmp stops at the count");
		check(platform::strnicmp("ab", "ABC", 3) < 0, "strnicmp at the end of the shorter text");
		check(platform::memicmp("A\0B", "a\0c", 3) < 0, "memicmp goes past a zero");
		check(std::strcmp(platform::strlwr(text), "heroes iv_x") == 0, "strlwr");
		check(std::strcmp(platform::strupr(text), "HEROES IV_X") == 0, "strupr");
		check(std::strcmp(platform::itoa(-120, number, 10), "-120") == 0, "itoa of a negative number");
		check(std::strcmp(platform::itoa(-1, number, 16), "ffffffff") == 0, "itoa takes a hexadecimal number as unsigned");
		check(std::strcmp(platform::itoa(0, number, 2), "0") == 0, "itoa of zero");
		check(platform::snprintf(small, sizeof(small), "%d", 123) == 3 && std::strcmp(small, "123") == 0,
        "_snprintf of a text that fits");
		std::memset(small, 'x', sizeof(small));
		check(platform::snprintf(small, sizeof(small), "%d", 1234) == 4 && std::memcmp(small, "1234", 4) == 0,
        "_snprintf of a text of the buffer's size: no zero, no failure");
		check(platform::snprintf(small, sizeof(small), "%d", 123456) == -1 && std::memcmp(small, "1234", 4) == 0,
        "_snprintf of a longer text: -1 and a full buffer");
	}
}

i32 main()
{
	random_sequence();
	runtime_names();
	if (g_failures == 0)
		std::printf("platform: passed\n");
	return g_failures == 0 ? 0 : 1;
}
