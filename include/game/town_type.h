// The six alignments, in the order of the towns.
#ifndef TOWN_TYPE_H
#define TOWN_TYPE_H

#include <string>

#include "fixed_ints.h"

enum t_town_type : i32
{
	k_town_none = -1,
	k_town_life,
	k_town_order,
	k_town_death,
	k_town_chaos,
	k_town_nature,
	k_town_might,
	k_town_type_count,
	k_town_neutral = k_town_type_count // of creatures, hero classes and buildings that no town has
};

extern char const* const k_town_keyword[k_town_type_count];

t_town_type get_town_type(std::string const& keyword);

#endif
