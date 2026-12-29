// What a random object of a map can take its alignment from.
#ifndef LINK_TYPE_H
#define LINK_TYPE_H

#include <string>

#include "fixed_ints.h"

enum t_random_object_link_type : i32
{
	k_link_none,
	k_link_player,
	k_link_town,
	k_link_type_count
};

extern char const* const k_link_type_keyword[k_link_type_count];

t_random_object_link_type get_link_type(std::string const& keyword); // k_link_none if unknown

#endif
