#include "precompiled.h"

#include "network_player_map.h"

#include "network_manager.h"
#include "player_setup.h"

// Dead in retail (never reached): check_player_passwords asks contains() first. The name is ours.
static unsigned long const k_no_network_id = -1;

VA(0x007db460, 0xa8)
t_network_player_map::t_network_player_map()
{
}

VA(0x007db510, 0x1a1)
t_network_player_map::t_network_player_map(t_player_setup const* setups)
{
	unsigned long local_id = get_network_manager()->get_local_player_id();

	for (int i = 0; i < k_max_players; i++)
	{
		if (setups[i].network_id == k_no_network_player || setups[i].network_id == local_id)
			continue;
		insert(value_type(setups[i].color, setups[i].network_id));
	}
}

VA(0x007db6c0, 0x4d)
unsigned long t_network_player_map::get_network_id(t_player_color color) const
{
	const_iterator id = find(color);

	if (id == end())
		return k_no_network_id;
	return id->second;
}

VA(0x007db710, 0x56)
bool t_network_player_map::contains(t_player_color color) const
{
	return find(color) != end();
}
