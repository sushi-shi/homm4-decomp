#include "precompiled.h"

#include "network_player_map.h"

#include "network_manager.h"
#include "player_setup.h"

t_network_player_map::t_network_player_map()
{
}

t_network_player_map::t_network_player_map(t_player_setup const* setups)
{
	u32 local_id = get_network_manager()->get_local_player_id();

	for (i32 i = 0; i < k_max_players; i++)
	{
		if (setups[i].network_id == 0 || setups[i].network_id == local_id)
			continue;
		insert(value_type(setups[i].color, setups[i].network_id));
	}
}

u32 t_network_player_map::get_network_id(t_player_color color) const
{
	const_iterator id = find(color);

	if (id == end())
		return -1;
	return id->second;
}

bool t_network_player_map::contains(t_player_color color) const
{
	return find(color) != end();
}
