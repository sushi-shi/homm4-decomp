#include "precompiled.h"

#include "battlefield_preset_map_in_game.h"

#include "battlefield_preset_map.h"
#include "va.h"

// Dead in retail (never called).
t_battlefield_preset_map_in_game::t_battlefield_preset_map_in_game()
{
}

VA(0x00585440, 0x68)
t_battlefield_preset_map_in_game::t_battlefield_preset_map_in_game(t_battlefield_preset_map& map)
	: m_passability_map(map.m_passability_map), m_bitmap_group(map.m_bitmap_group)
{
}

VA(0x005854b0, 0x64)
t_battlefield_preset_map_in_game::~t_battlefield_preset_map_in_game()
{
}

VA(0x00585520, 0x1d)
t_counted_ptr<t_battlefield_passablity_map> t_battlefield_preset_map_in_game::get_passability_map()
{
	return m_passability_map;
}

VA(0x00585540, 0x7)
t_bitmap_layer& t_battlefield_preset_map_in_game::get_backdrop()
{
	return m_bitmap_group[0];
}
