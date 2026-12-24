#include "precompiled.h"

#include "link_type.h"

#include "enum_operators.h"
#include "string_insensitive_compare.h"
#include "va.h"

DATA(0x0098ad44)
extern char const* const k_link_type_keyword[k_link_type_count] = {
	"none",
	"player",
	"town",
};

VA(0x0075c7c0, 0x36)
t_random_object_link_type get_link_type(std::string const& keyword)
{
	t_random_object_link_type type;

	for (type = t_random_object_link_type(0); type < k_link_type_count; enum_incr(type))
	{
		if (string_insensitive_compare(k_link_type_keyword[type], keyword) == 0)
			return type;
	}
	return k_link_none;
}
