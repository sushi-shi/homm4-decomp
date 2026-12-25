#include "precompiled.h"

#include "obstacle_type.h"

#include "elements_of.h"
#include "enum_map.h"
// Evidence: the game has a copy of k_pi here. Another header may have brought it.
#include "screen_point.h"
#include "va.h"

namespace
{
	DATA(0x0098d960)
	t_char_ptr_pair const k_keywords[] = {
		{ k_obstacle_autumn_tree, "autumn_tree" },
		{ k_obstacle_black_rock, "black_rock" },
		{ k_obstacle_bones, "bones" },
		{ k_obstacle_burnt_log, "burnt_log" },
		{ k_obstacle_cactus, "cactus" },
		{ k_obstacle_crack, "crack" },
		{ k_obstacle_crate, "crate" },
		{ k_obstacle_dead_tree, "dead_tree" },
		{ k_obstacle_decidous_tree, "decidous_tree" },
		{ k_obstacle_desert_tree, "desert_tree" },
		{ k_obstacle_dry_shrub, "dry_shrub" },
		{ k_obstacle_evergreen_tree, "evergreen_tree" },
		{ k_obstacle_geyser, "geyser" },
		{ k_obstacle_green_log, "green_log" },
		{ k_obstacle_gray_rock, "gray_rock" },
		{ k_obstacle_green_rock, "green_rock" },
		{ k_obstacle_lava_crack, "lava_crack" },
		{ k_obstacle_log, "log" },
		{ k_obstacle_mushroom, "mushroom" },
		{ k_obstacle_rope, "rope" },
		{ k_obstacle_sack, "sack" },
		{ k_obstacle_sandy_rock, "sandy_rock" },
		{ k_obstacle_shrub, "shrub" },
		{ k_obstacle_snow_log, "snow_log" },
		{ k_obstacle_snow_rock, "snow_rock" },
		{ k_obstacle_snow_shrub, "snow_shrub" },
		{ k_obstacle_snow_tree, "snow_tree" },
		{ k_obstacle_sparkles, "sparkles" },
		{ k_obstacle_stalagmite, "stalagmite" },
		{ k_obstacle_stump, "stump" },
		{ k_obstacle_swamp_log, "swamp_log" },
		{ k_obstacle_swamp_shrub, "swamp_shrub" },
		{ k_obstacle_swamp_tree, "swamp_tree" },
		{ k_obstacle_tan_rock, "tan_rock" },
		{ k_obstacle_castle_gate, "castle_gate" },
		{ k_obstacle_castle_tower, "castle_tower" },
		{ k_obstacle_castle_wall, "castle_wall" },
		{ k_obstacle_special, "special" },
	};
	int const             k_keyword_count = ELEMENTS_OF(k_keywords);

	t_enum_map<t_obstacle_type> k_keyword_map(k_keywords, k_keywords + k_keyword_count, k_obstacle_type_count,
	                                          k_obstacle_none);
}

VA(0x007c8830, 0x13a)
t_obstacle_type get_obstacle_type(std::string const& keyword)
{
	return k_keyword_map[keyword];
}

VA(0x007c8970, 0x23)
std::string get_obstacle_keyword(t_obstacle_type type)
{
	return k_keyword_map[type];
}
