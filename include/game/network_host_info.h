// A game that a computer in the network offers.
#ifndef NETWORK_HOST_INFO_H
#define NETWORK_HOST_INFO_H

#include <string>
#define NOMINMAX // std::numeric_limits<>::max() is used
#include <windows.h>

#include "difficulty.h"
#include "network_address.h"

struct t_network_host_info
{
	t_network_address address;
	bool              is_started; // nobody can join any more
	std::string       map_description;
	t_difficulty      map_difficulty;
	GUID              session_id;
	std::string       map_name;
	bool              has_password;
	unsigned long     ping; // milliseconds for one way
	int               player_count;
	std::string       session_name;
	int               expansion; // the t_expansion_version that the map needs
}; // SIZE(t_network_host_info, 0x60)

#endif
