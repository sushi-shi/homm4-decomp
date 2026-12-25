#include "precompiled.h"

#include "standard_campaign_id.h"

#include <assert.h>

#include "enum_operators.h"

std::string const& get_keyword(t_standard_campaign_id id)
{
	assert(id >= 0 && id < k_standard_campaign_count);

	static std::string const s_campaign_keywords[k_standard_campaign_count] = {
		"tutorial",
		"life",
		"order",
		"death",
		"chaos",
		"nature",
		"might",
		"death_life",
		"order_chaos",
		"archmage",
		"dogwoggle",
		"bard",
		"gathering_storm",
		"erutan_nature",
		"mongo_might",
		"mysterio_order",
		"spazz_chaos",
		"tarkin_death",
		"winds_of_war",
	};

	return s_campaign_keywords[id];
}

t_standard_campaign_id get_standard_campaign_id(std::string const& keyword)
{
	t_standard_campaign_id id;

	for (id = t_standard_campaign_id(0); true; enum_incr(id))
	{
		if (id >= k_standard_campaign_count)
			return k_standard_campaign_none;
		if (get_keyword(id) == keyword)
			return id;
	}
}
