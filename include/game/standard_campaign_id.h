// The campaigns that come with the game and its two additions.
#ifndef STANDARD_CAMPAIGN_ID_H
#define STANDARD_CAMPAIGN_ID_H

#include <string>

#include "fixed_ints.h"

enum t_standard_campaign_id : i32
{
	k_standard_campaign_none = -1,
	k_standard_campaign_tutorial,
	k_standard_campaign_life,
	k_standard_campaign_order,
	k_standard_campaign_death,
	k_standard_campaign_chaos,
	k_standard_campaign_nature,
	k_standard_campaign_might,
	k_standard_campaign_death_life,
	k_standard_campaign_order_chaos,
	k_standard_campaign_archmage,
	k_standard_campaign_dogwoggle,
	k_standard_campaign_bard,
	k_standard_campaign_gathering_storm,
	k_standard_campaign_erutan_nature,
	k_standard_campaign_mongo_might,
	k_standard_campaign_mysterio_order,
	k_standard_campaign_spazz_chaos,
	k_standard_campaign_tarkin_death,
	k_standard_campaign_winds_of_war,
	k_standard_campaign_count
};

std::string const&     get_keyword(t_standard_campaign_id id);
t_standard_campaign_id get_standard_campaign_id(std::string const& keyword); // k_standard_campaign_none if unknown

#endif
