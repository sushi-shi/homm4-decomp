#include "precompiled.h"

#include "obelisk_reward_type.h"

#include "enum_operators.h"
#include "string_insensitive_compare.h"

extern std::string const k_obelisk_reward_keywords[k_obelisk_reward_type_count] = {
	"artifact",
	"material",
};

t_obelisk_reward_type get_reward_type_from_keyword(std::string const& keyword)
{
	t_obelisk_reward_type type;

	for (type = k_obelisk_reward_artifact; type < k_obelisk_reward_type_count; enum_incr(type))
	{
		if (string_insensitive_compare(keyword, k_obelisk_reward_keywords[type]) == 0)
			return type;
	}
	return k_obelisk_reward_type_count;
}
