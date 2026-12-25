#include "precompiled.h"

#include "battlefield_preset_map_in_game.h"

#include "battlefield_preset_map.h"

// Never called.
t_battlefield_preset_map_in_game::t_battlefield_preset_map_in_game()
{
}

t_battlefield_preset_map_in_game::t_battlefield_preset_map_in_game(t_battlefield_preset_map& map)
	: m_passability_map(map.m_passability_map), m_bitmap_group(map.m_bitmap_group)
{
}

t_battlefield_preset_map_in_game::~t_battlefield_preset_map_in_game()
{
}

t_counted_ptr<t_battlefield_passablity_map> t_battlefield_preset_map_in_game::get_passability_map()
{
	return m_passability_map;
}

t_bitmap_layer& t_battlefield_preset_map_in_game::get_backdrop()
{
	return m_bitmap_group[0];
}
