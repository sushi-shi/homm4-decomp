#include "precompiled.h"

#include "town_type.h"

#include "va.h"

DATA(0x00996634)
extern char const* const k_town_keyword[k_town_type_count] = { "life", "order", "death", "chaos", "nature", "might" };

// The town type with this keyword, or k_town_type_count if there is none.
VA(0x008a9be0, 0x45)
t_town_type get_town_type(std::string const& keyword)
{
	int i;

	for (i = 0; i < k_town_type_count; i++)
	{
		if (_strcmpi(keyword.c_str(), k_town_keyword[i]) == 0)
			return static_cast<t_town_type>(i);
	}
	return k_town_type_count;
}
