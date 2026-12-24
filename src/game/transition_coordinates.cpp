#include "precompiled.h"

#include "transition_coordinates.h"

#include <assert.h>
#include <string.h>

#include "va.h"

// The codes that the masks of a set exist for.
DATA(0x0099756c)
static int const k_ocean_transition_codes[] = {
	33, 30, 300, 3000, 3300, 3102, 3023, 2310, 3, 1003, 2, 2000,
	21, 330, 3003, 20, 200, 3103, 31, 210, 1000, 2010, 230, 1002,
	1, 310, 1200, 120, 12, 233, 23, 10, 3310, 2001, 1033, 2100,
	100, 2300, 3100, 3002, 1020, 1023, 2330, 231, 4, 40, 400, 4000
};

DATA(0x0099762c)
static int const k_land_transition_codes[] = {
	201, 3333, 1233, 1010, 212, 103, 1203, 1030, 312, 121, 3123, 2020,
	2101, 2121, 2021, 302, 2301, 3330, 1210, 3020, 1012, 3303, 1202, 1230,
	2031, 1212, 3120, 3012, 3033, 102, 333, 3030, 3302, 2030, 202, 123,
	301, 203, 2120, 101, 2331, 331, 303, 3010, 3312, 4, 40, 400,
	4000
};

DATA(0x009976f0)
static int const k_river_transition_codes[] = {
	201, 1233, 1010, 212, 103, 1203, 1030, 312, 121, 3123, 2020, 2101,
	2121, 2010, 2021, 302, 1200, 120, 12, 2301, 3330, 1210, 3020, 1012,
	3303, 3310, 1202, 1230, 2031, 1212, 3120, 3012, 2001, 102, 3030, 3302,
	2030, 202, 123, 301, 203, 2120, 1020, 101, 2331, 331, 303, 3010,
	3312
};

VA(0x008c4c50, 0x46)
int translate_transition_code(int code)
{
	int result = 0;
	int divisor = 1;

	for (int i = 0; i < 4; i++)
	{
		int digit = code / divisor % 10;

		if (digit == 4)
			return k_transition_code_count - 1 - i;
		result = result << 2 | digit;
		divisor *= 10;
	}
	return result;
}

static void set_codes(bool* flags, int const* codes, int count)
{
	memset(flags, 0, k_transition_code_count * sizeof(bool));
	while (count--)
		flags[translate_transition_code(codes[count])] = true;
}

// Dead in retail (never called): the linker removed it, but its table is there.
bool is_ocean_transition_code(int code)
{
	static bool s_is_ocean_transition_code[k_transition_code_count];
	static bool s_is_initialized = false;

	if (!s_is_initialized)
	{
		s_is_initialized = true;
		set_codes(s_is_ocean_transition_code, k_ocean_transition_codes,
		          sizeof(k_ocean_transition_codes) / sizeof(k_ocean_transition_codes[0]));
	}
	return s_is_ocean_transition_code[code];
}

VA(0x008c4ca0, 0x9e)
bool is_land_transition_code(int code)
{
	DATA(0x00ad1b54)
	static bool s_is_land_transition_code[k_transition_code_count];
	DATA(0x00ad1d5d)
	static bool s_is_land_initialized = false;

	if (!s_is_land_initialized)
	{
		s_is_land_initialized = true;
		set_codes(s_is_land_transition_code, k_land_transition_codes,
		          sizeof(k_land_transition_codes) / sizeof(k_land_transition_codes[0]));
	}
	return s_is_land_transition_code[code];
}

// Dead in retail (never called): the linker removed it, but its table is there.
bool is_river_transition_code(int code)
{
	static bool s_is_river_transition_code[k_transition_code_count];
	static bool s_is_initialized = false;

	if (!s_is_initialized)
	{
		s_is_initialized = true;
		set_codes(s_is_river_transition_code, k_river_transition_codes,
		          sizeof(k_river_transition_codes) / sizeof(k_river_transition_codes[0]));
	}
	return s_is_river_transition_code[code];
}
