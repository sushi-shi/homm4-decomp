#include "precompiled.h"

#include "abbreviate_number.h"

#include "elements_of.h"
#include "font.h"
#include "format_string.h"
#include "va.h"

DATA(0x00970358)
static char const* const k_suffixes[] = { "", "k", "M", "G" };

int const k_suffix_count = ELEMENTS_OF(k_suffixes);

VA(0x00401450, 0x20b)
static std::string insert_commas(int number)
{
	std::string result;

	while (number >= 1000)
	{
		result = "," + format_string("%03i", number % 1000) + result;
		number /= 1000;
	}
	if (number > 0 || result.empty())
		result = format_string("%i", number) + result;
	return result;
}

// Shortens the number until its text has at most max_length characters: 1234567 is tried as
// 1,234,567, 1,234.5k, 1,234k and 1.2M, and 1M is the end. What is cut off is not rounded.
VA(0x00401000, 0x446)
std::string abbreviate_number(int number, int max_length)
{
	std::string sign;
	std::string result;
	int         i;

	if (number < 0)
	{
		sign = "-";
		number = -number;
	}
	for (i = 0; i < k_suffix_count - 1; i++)
	{
		result = sign + insert_commas(number) + k_suffixes[i];
		if (number < 1000 || result.length() <= max_length)
			return result;
		number /= 100;
		result = sign + insert_commas(number / 10) + "." + format_string("%i", number % 10) + k_suffixes[i + 1];
		if (result.length() <= max_length)
			return result;
		number /= 10;
	}
	return sign + insert_commas(number) + k_suffixes[i];
}

// Shortens the number until its text is at most max_width pixels wide.
VA(0x00401660, 0x479)
std::string abbreviate_number(int number, t_font const& font, int max_width)
{
	std::string sign;
	std::string result;
	int         i;

	if (number < 0)
	{
		sign = "-";
		number = -number;
	}
	for (i = 0; i < k_suffix_count - 1; i++)
	{
		result = sign + insert_commas(number) + k_suffixes[i];
		if (number < 1000 || font.get_width(result.c_str()) <= max_width)
			return result;
		number /= 100;
		result = sign + insert_commas(number / 10) + "." + format_string("%i", number % 10) + k_suffixes[i + 1];
		if (font.get_width(result.c_str()) <= max_width)
			return result;
		number /= 10;
	}
	return sign + insert_commas(number) + k_suffixes[i];
}
