// What the obelisks of a map lead to.
#ifndef OBELISK_REWARD_TYPE_H
#define OBELISK_REWARD_TYPE_H

#include <string>

// Evidence: the keywords (0x00ac08c0) in this order.
enum t_obelisk_reward_type
{
	k_obelisk_reward_artifact,
	k_obelisk_reward_material,
	k_obelisk_reward_type_count
};

extern std::string const k_obelisk_reward_keywords[k_obelisk_reward_type_count];

// k_obelisk_reward_type_count if no reward has that name.
t_obelisk_reward_type get_reward_type_from_keyword(std::string const& keyword);

#endif
