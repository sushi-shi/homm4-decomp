// What the game knows about a player of a network game.
#ifndef NETWORK_PLAYER_INFO_H
#define NETWORK_PLAYER_INFO_H

#include <string>

struct t_network_player_info
{
	t_network_player_info()
		: is_host(false), is_local(false)
	{
	}

	bool        is_host;
	bool        is_local; // sits at this computer
	std::string name;
};

#endif
