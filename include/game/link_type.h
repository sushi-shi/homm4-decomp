// What a random object of a map can take its alignment from.
#ifndef LINK_TYPE_H
#define LINK_TYPE_H

#include <string>

// Evidence: the keywords (0x0098ad44) in this order.
enum t_random_object_link_type
{
	k_link_none,
	k_link_player,
	k_link_town,
	k_link_type_count
};

extern char const* const k_link_type_keyword[k_link_type_count];

t_random_object_link_type get_link_type(std::string const& keyword); // k_link_none if unknown

#endif
