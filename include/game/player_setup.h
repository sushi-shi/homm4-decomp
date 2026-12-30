// What was chosen for a player before the game began.
#ifndef PLAYER_SETUP_H
#define PLAYER_SETUP_H

#include <string>
#include <vector>

#include "fixed_ints.h"
#include "player_color.h"
#include "town_type.h"

class t_map_header;

struct t_player_setup
{
	std::string    name;
	bool           is_human;
	t_player_color color;
	t_town_type    alignment; // k_town_none for a random one
	u32  network_id; // of the player who has taken the color, or k_no_network_player
};

std::vector<t_player_setup> create_default_player_setup_vector(t_map_header const& header);

#endif
