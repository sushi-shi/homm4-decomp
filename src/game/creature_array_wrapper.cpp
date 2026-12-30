#include "precompiled.h"
#include "creature_array_wrapper.h"
#include "adventure_map.h"
#include "adventure_map_window.h"

t_creature_array_wrapper::t_creature_array_wrapper(t_adventure_map* map, i32 player_number, i32 movement)
	: m_movement(movement), m_map(map), m_owner_number(player_number)
{
}

t_adventure_frame* t_creature_array_wrapper::get_adventure_frame() const
{
	t_adventure_map* map = get_map();

	if (map != NULL)
	{
		t_adventure_map_window* window = map->get_map_window();

		if (window != NULL)
			return window->get_frame();
	}
	return NULL;
}

t_adventure_map* t_creature_array_wrapper::get_map() const
{
	return m_map;
}

i32 t_creature_array_wrapper::get_movement(bool at_sea) const
{
	return m_movement;
}

i32 t_creature_array_wrapper::get_max_movement(bool at_sea) const
{
	return m_movement;
}

i32 t_creature_array_wrapper::get_owner_number() const
{
	return m_owner_number;
}

t_adv_map_point t_creature_array_wrapper::get_position() const
{
	return m_position;
}

bool t_creature_array_wrapper::get_virtual_position(t_adv_map_point& result) const
{
	result = m_position;
	return true;
}

void t_creature_array_wrapper::set_position(t_adv_map_point const& position)
{
	m_position = position;
}
