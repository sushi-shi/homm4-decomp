#include "precompiled.h"

#include "creature_array_wrapper.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"

#include "va.h"

VA(0x00647dd0, 0xb4)
t_creature_array_wrapper::t_creature_array_wrapper(t_adventure_map* map, int owner_number, int movement)
	: m_movement(movement), m_map(map), m_owner_number(owner_number)
{
}

VA(0x00647ee0, 0x2a)
t_adventure_frame* t_creature_array_wrapper::get_adventure_frame() const
{
	t_adventure_map* map = get_map();

	if (map != 0)
	{
		t_adventure_map_window* window = map->get_map_window();

		if (window != 0)
			return window->get_frame();
	}
	return 0;
}

VA(0x00647f10, 0x4)
t_adventure_map* t_creature_array_wrapper::get_map() const
{
	return m_map;
}

VA(0x00647f20, 0x6)
int t_creature_array_wrapper::get_movement(bool at_sea) const
{
	return m_movement;
}

VA(0x00647f30, 0x4)
int t_creature_array_wrapper::get_owner_number() const
{
	return m_owner_number;
}

VA(0x00647f40, 0x24)
t_adv_map_point t_creature_array_wrapper::get_position() const
{
	return m_position;
}

VA(0x00647f70, 0x22)
bool t_creature_array_wrapper::get_virtual_position(t_adv_map_point& result) const
{
	result = m_position;
	return true;
}
