// A game that a computer in the network offers.
#ifndef NETWORK_HOST_INFO_H
#define NETWORK_HOST_INFO_H

#include <string>

#include "get_application_guid.h"
#include "network_address.h"

struct t_network_host_info
{
	t_network_address address;
	bool              is_started; // nobody can join any more
	std::string       map_description;
	int               map_difficulty;
	GUID              id;
	std::string       map_name;
	bool              has_password;
	u32               ping; // milliseconds for one way
	int               player_count;
	std::string       name;
	int               expansion; // the addition to the game that the map needs
};

#endif
